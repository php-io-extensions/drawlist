/*
 * DrawComparison: what a tree looked like the last time it was compared, and the
 * rects where it differs now.
 */

#include "runtime.h"
#include "../stubs/DrawComparison_arginfo.h"

zend_class_entry *phpdl_ce_DrawComparison;
static zend_object_handlers phpdl_comparison_handlers;

/* ---------------------------------------------------------------- what was seen */

static void phpdl_chain_release(dl_chain *chain)
{
	while (chain != NULL && --chain->refcount == 0) {
		dl_chain *above = chain->above;

		efree(chain->numbers);
		efree(chain);
		chain = above;
	}
}

static bool phpdl_chain_equal(const dl_chain *a, const dl_chain *b)
{
	while (a != NULL && b != NULL) {
		if (a->depth != b->depth || !dl_matrix_equal(a->m, b->m)
				|| !phpdl_segments_equal(a->kinds, a->nkinds, a->numbers, a->nnumbers, b->kinds, b->nkinds, b->numbers, b->nnumbers)) {
			return false;
		}
		a = a->above;
		b = b->above;
	}
	return a == NULL && b == NULL;
}

static void phpdl_leaves_free(dl_leaves *leaves)
{
	dl_leaves gone = *leaves;

	memset(leaves, 0, sizeof(*leaves));
	for (uint32_t i = 0; i < gone.n; i++) {
		phpdl_chain_release(gone.v[i].clips);
		OBJ_RELEASE(gone.v[i].picture);
	}
	if (gone.v != NULL) {
		efree(gone.v);
	}
}

/*
 * Appends the pictures under `group` in paint order, each with what applies to it. False, with
 * the refusal thrown, when a product of matrices is not finite.
 */
static bool phpdl_gather(const phpdl_group *group, const double above[6], double opacity, dl_chain *clips, dl_leaves *leaves)
{
	double m[6], bad = 0.0;
	dl_chain *own = NULL;
	bool whole = true;

	if (group->matrix != NULL) {
		if (!dl_matrix_multiply(above, phpdl_matrix_from(group->matrix)->m, m, &bad)) {
			phpdl_refuse(DL_NOT_FINITE, "matrix", bad, "A product of the groups' matrices is not finite, got %g.", bad);
			return false;
		}
	} else {
		memcpy(m, above, sizeof(m));
	}
	opacity *= group->opacity;
	if (group->clip != NULL) {
		const dl_geometry *path = &phpdl_path_from(group->clip)->geometry;

		own = emalloc(sizeof(dl_chain));
		own->refcount = 1;
		own->depth = clips == NULL ? 1 : clips->depth + 1;
		own->above = clips;
		if (clips != NULL) {
			clips->refcount++;
		}
		/* The numbers first, so they are aligned, and the kinds after them in the same allocation. */
		own->numbers = safe_emalloc((size_t) path->nnumbers, sizeof(double), (size_t) path->nkinds + 1);
		own->kinds = (uint8_t *) (own->numbers + path->nnumbers);
		own->nkinds = path->nkinds;
		own->nnumbers = path->nnumbers;
		if (path->nnumbers > 0) {
			memcpy(own->numbers, path->numbers, (size_t) path->nnumbers * sizeof(double));
		}
		if (path->nkinds > 0) {
			memcpy(own->kinds, path->kinds, path->nkinds);
		}
		memcpy(own->m, m, sizeof(m));
		clips = own;
	}

	for (uint32_t i = 0; whole && i < group->n; i++) {
		zend_object *child = group->children[i];
		phpdl_picture *picture;
		dl_leaf *leaf;

		if (child->ce == phpdl_ce_DrawGroup) {
			whole = phpdl_gather(phpdl_group_from(child), m, opacity, clips, leaves);
			continue;
		}
		picture = phpdl_picture_from(child);
		if (!phpdl_picture_measure(picture)) {
			whole = false;
			continue;
		}
		if (leaves->n == leaves->cap) {
			leaves->cap = leaves->cap == 0 ? 8 : leaves->cap * 2;
			leaves->v = safe_erealloc(leaves->v, leaves->cap, sizeof(dl_leaf), 0);
		}
		leaf = &leaves->v[leaves->n++];
		leaf->picture = child;
		GC_ADDREF(child);
		memcpy(leaf->m, m, sizeof(m));
		leaf->opacity = opacity;
		leaf->clips = clips;
		if (clips != NULL) {
			clips->refcount++;
		}
		leaf->has_box = picture->has_box;
		leaf->box = picture->has_box ? dl_box_through(picture->box, m) : picture->box;
	}
	phpdl_chain_release(own);
	return whole;
}

static bool phpdl_leaf_equal(const dl_leaf *a, const dl_leaf *b)
{
	return dl_matrix_equal(a->m, b->m)
		&& a->opacity == b->opacity
		&& a->has_box == b->has_box
		&& (!a->has_box || dl_box_equal(a->box, b->box))
		&& phpdl_chain_equal(a->clips, b->clips);
}

/* Adds the leaf's box as [x, y, width, height], unless it draws nothing or its box is the one in `unless`. */
static void phpdl_push_rect(zval *rects, const dl_leaf *leaf, const dl_leaf *unless)
{
	double rect[4];
	zval list;

	if (!leaf->has_box || (unless != NULL && unless->has_box && dl_box_equal(leaf->box, unless->box))) {
		return;
	}
	rect[0] = leaf->box.x0;
	rect[1] = leaf->box.y0;
	rect[2] = leaf->box.x1 - leaf->box.x0;
	rect[3] = leaf->box.y1 - leaf->box.y0;
	phpdl_return_numbers(&list, rect, 4);
	add_next_index_zval(rects, &list);
}

static void phpdl_compare(const dl_leaves *before, const dl_leaves *now, zval *rects)
{
	HashTable was;
	uint32_t common = 0;
	uint32_t *order = safe_emalloc(now->n, sizeof(uint32_t), 0);
	uint32_t *positions = safe_emalloc(now->n, sizeof(uint32_t), 0);
	uint32_t *tails = safe_emalloc(now->n, sizeof(uint32_t), 0);
	size_t *tail_at = safe_emalloc(now->n, sizeof(size_t), 0);
	size_t *previous = safe_emalloc(now->n, sizeof(size_t), 0);
	bool *run = safe_emalloc(now->n, sizeof(bool), 0);
	bool *stays = ecalloc(now->n + 1, sizeof(bool));
	bool *present = ecalloc(before->n + 1, sizeof(bool));
	/* For each picture now, its place before, or UINT32_MAX when it is new. */
	uint32_t *old = safe_emalloc(now->n, sizeof(uint32_t), 0);

	zend_hash_init(&was, before->n, NULL, NULL, false);
	for (uint32_t at = 0; at < before->n; at++) {
		zval place;

		ZVAL_LONG(&place, at);
		zend_hash_index_update(&was, before->v[at].picture->handle, &place);
	}
	for (uint32_t at = 0; at < now->n; at++) {
		zval *place = zend_hash_index_find(&was, now->v[at].picture->handle);

		old[at] = place == NULL ? UINT32_MAX : (uint32_t) Z_LVAL_P(place);
		if (place != NULL) {
			order[common] = old[at];
			positions[common] = at;
			common++;
		}
	}
	dl_longest_run(order, common, tails, tail_at, previous, run);
	for (uint32_t i = 0; i < common; i++) {
		if (run[i]) {
			stays[positions[i]] = true;
		}
	}

	for (uint32_t at = 0; at < now->n; at++) {
		const dl_leaf *leaf = &now->v[at];
		const dl_leaf *gone = NULL;

		if (old[at] != UINT32_MAX) {
			gone = &before->v[old[at]];
			present[old[at]] = true;
			if (stays[at] && phpdl_leaf_equal(gone, leaf)) {
				continue;
			}
			phpdl_push_rect(rects, gone, NULL);
		}
		phpdl_push_rect(rects, leaf, gone);
	}
	for (uint32_t at = 0; at < before->n; at++) {
		if (!present[at]) {
			phpdl_push_rect(rects, &before->v[at], NULL);
		}
	}

	zend_hash_destroy(&was);
	efree(order);
	efree(positions);
	efree(tails);
	efree(tail_at);
	efree(previous);
	efree(run);
	efree(stays);
	efree(present);
	efree(old);
}

/* ---------------------------------------------------------------- the object */

static zend_object *phpdl_comparison_create(zend_class_entry *ce)
{
	phpdl_comparison *c = zend_object_alloc(sizeof(phpdl_comparison), ce);

	c->root = NULL;
	memset(&c->seen, 0, sizeof(c->seen));
	zend_object_std_init(&c->std, ce);
	object_properties_init(&c->std, ce);
	c->std.handlers = &phpdl_comparison_handlers;
	return &c->std;
}

static void phpdl_comparison_free(zend_object *object)
{
	phpdl_comparison *c = phpdl_comparison_from(object);
	zend_object *root = c->root;

	c->root = NULL;
	phpdl_leaves_free(&c->seen);
	if (root != NULL) {
		OBJ_RELEASE(root);
	}
	zend_object_std_dtor(object);
}

static HashTable *phpdl_comparison_gc(zend_object *object, zval **table, int *count)
{
	phpdl_comparison *c = phpdl_comparison_from(object);
	zend_get_gc_buffer *buffer = zend_get_gc_buffer_create();

	if (c->root != NULL) {
		zend_get_gc_buffer_add_obj(buffer, c->root);
	}
	for (uint32_t i = 0; i < c->seen.n; i++) {
		zend_get_gc_buffer_add_obj(buffer, c->seen.v[i].picture);
	}
	zend_get_gc_buffer_use(buffer, table, count);
	return zend_std_get_properties(object);
}

ZEND_METHOD(DrawComparison, __construct)
{
	phpdl_comparison *c = phpdl_comparison_from(Z_OBJ_P(ZEND_THIS));
	zend_object *root;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ_OF_CLASS(root, phpdl_ce_DrawGroup)
	ZEND_PARSE_PARAMETERS_END();

	if (c->root != NULL) {
		zend_throw_error(NULL, "A DrawComparison is constructed once.");
		RETURN_THROWS();
	}
	GC_ADDREF(root);
	c->root = root;
}

ZEND_METHOD(DrawComparison, differences)
{
	phpdl_comparison *c;
	dl_leaves now = {NULL, 0, 0}, before;
	double identity[6];

	ZEND_PARSE_PARAMETERS_NONE();

	c = phpdl_comparison_from(Z_OBJ_P(ZEND_THIS));
	if (c->root == NULL) {
		zend_throw_error(NULL, "The DrawComparison was never constructed.");
		RETURN_THROWS();
	}
	dl_matrix_identity(identity);
	if (!phpdl_gather(phpdl_group_from(c->root), identity, 1.0, NULL, &now)) {
		phpdl_leaves_free(&now);
		RETURN_THROWS();
	}
	array_init(return_value);
	phpdl_compare(&c->seen, &now, return_value);

	/* The new walk is held before the old one is let go: letting go can run PHP code. */
	before = c->seen;
	c->seen = now;
	phpdl_leaves_free(&before);
}

void phpdl_register_DrawComparison(void)
{
	phpdl_ce_DrawComparison = register_class_DrawComparison();
	phpdl_ce_DrawComparison->create_object = phpdl_comparison_create;

	memcpy(&phpdl_comparison_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_comparison_handlers.offset = XtOffsetOf(phpdl_comparison, std);
	phpdl_comparison_handlers.free_obj = phpdl_comparison_free;
	phpdl_comparison_handlers.get_gc = phpdl_comparison_gc;
	phpdl_comparison_handlers.clone_obj = NULL;
}
