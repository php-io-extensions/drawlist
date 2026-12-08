/*
 * DrawGroup: a branch of the tree and the values that apply under it.
 */

#include "runtime.h"
#include "../stubs/DrawGroup_arginfo.h"

zend_class_entry *phpdl_ce_DrawGroup;
static zend_object_handlers phpdl_group_handlers;

/* Where a node keeps the group that holds it. */
static zend_object **phpdl_holder_of(zend_object *node)
{
	return node->ce == phpdl_ce_DrawGroup ? &phpdl_group_from(node)->holder : &phpdl_picture_from(node)->holder;
}

/* The revision of this group, and of every group above it, rises by one. */
static void phpdl_touch(zend_object *group)
{
	for (; group != NULL; group = phpdl_group_from(group)->holder) {
		phpdl_group_from(group)->revision++;
	}
}

static zend_object *phpdl_group_create(zend_class_entry *ce)
{
	phpdl_group *g = zend_object_alloc(sizeof(phpdl_group), ce);

	g->holder = NULL;
	g->children = NULL;
	g->n = 0;
	g->cap = 0;
	g->revision = 1;
	g->matrix = NULL;
	g->clip = NULL;
	g->opacity = 1.0;
	zend_object_std_init(&g->std, ce);
	object_properties_init(&g->std, ce);
	g->std.handlers = &phpdl_group_handlers;
	return &g->std;
}

static void phpdl_group_free(zend_object *object)
{
	phpdl_group *g = phpdl_group_from(object);
	zend_object **children = g->children, *matrix = g->matrix, *clip = g->clip;
	uint32_t n = g->n;

	g->children = NULL;
	g->n = 0;
	g->cap = 0;
	g->matrix = NULL;
	g->clip = NULL;
	/* Every child loses its holder before any of them can be freed. */
	for (uint32_t i = 0; i < n; i++) {
		*phpdl_holder_of(children[i]) = NULL;
	}
	for (uint32_t i = 0; i < n; i++) {
		OBJ_RELEASE(children[i]);
	}
	if (children != NULL) {
		efree(children);
	}
	if (matrix != NULL) {
		OBJ_RELEASE(matrix);
	}
	if (clip != NULL) {
		OBJ_RELEASE(clip);
	}
	zend_object_std_dtor(object);
}

/* Everything the group holds that is counted. The holder is not, so it is not reported. */
static HashTable *phpdl_group_gc(zend_object *object, zval **table, int *count)
{
	phpdl_group *g = phpdl_group_from(object);
	zend_get_gc_buffer *buffer = zend_get_gc_buffer_create();

	for (uint32_t i = 0; i < g->n; i++) {
		zend_get_gc_buffer_add_obj(buffer, g->children[i]);
	}
	if (g->matrix != NULL) {
		zend_get_gc_buffer_add_obj(buffer, g->matrix);
	}
	if (g->clip != NULL) {
		zend_get_gc_buffer_add_obj(buffer, g->clip);
	}
	zend_get_gc_buffer_use(buffer, table, count);
	return zend_std_get_properties(object);
}

#define PHPDL_GROUP() phpdl_group_from(Z_OBJ_P(ZEND_THIS))

/* A child argument is a DrawGroup or a DrawPicture; arginfo does not hold an internal call to it. */
static bool phpdl_is_node(zend_object *child)
{
	if (child->ce == phpdl_ce_DrawGroup || child->ce == phpdl_ce_DrawPicture) {
		return true;
	}
	zend_argument_type_error(1, "must be of type DrawGroup|DrawPicture, %s given", ZSTR_VAL(child->ce->name));
	return false;
}

ZEND_METHOD(DrawGroup, attach)
{
	zend_object *child, *above;
	phpdl_group *g;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ(child)
	ZEND_PARSE_PARAMETERS_END();

	if (!phpdl_is_node(child)) {
		RETURN_THROWS();
	}
	for (above = Z_OBJ_P(ZEND_THIS); above != NULL; above = phpdl_group_from(above)->holder) {
		if (above == child) {
			phpdl_refuse(DL_UNDER_ITSELF, "child", 0.0, "A group does not go under itself or under a group inside it.");
			RETURN_THROWS();
		}
	}
	if (*phpdl_holder_of(child) != NULL) {
		phpdl_refuse(DL_HELD, "child", 0.0, "A node is held by one group at a time.");
		RETURN_THROWS();
	}
	g = PHPDL_GROUP();
	if (g->n == g->cap) {
		g->cap = g->cap == 0 ? 4 : g->cap * 2;
		g->children = safe_erealloc(g->children, g->cap, sizeof(zend_object *), 0);
	}
	GC_ADDREF(child);
	g->children[g->n++] = child;
	*phpdl_holder_of(child) = &g->std;
	phpdl_touch(&g->std);
}

ZEND_METHOD(DrawGroup, detach)
{
	zend_object *child;
	phpdl_group *g;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ(child)
	ZEND_PARSE_PARAMETERS_END();

	if (!phpdl_is_node(child)) {
		RETURN_THROWS();
	}
	g = PHPDL_GROUP();
	if (*phpdl_holder_of(child) != &g->std) {
		RETURN_FALSE;
	}
	for (uint32_t i = 0; i < g->n; i++) {
		if (g->children[i] == child) {
			memmove(&g->children[i], &g->children[i + 1], (g->n - i - 1) * sizeof(zend_object *));
			g->n--;
			*phpdl_holder_of(child) = NULL;
			phpdl_touch(&g->std);
			OBJ_RELEASE(child);
			break;
		}
	}
	RETURN_TRUE;
}

ZEND_METHOD(DrawGroup, holder)
{
	phpdl_group *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GROUP();
	if (g->holder == NULL) {
		RETURN_NULL();
	}
	RETURN_OBJ_COPY(g->holder);
}

ZEND_METHOD(DrawGroup, children)
{
	phpdl_group *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GROUP();
	array_init_size(return_value, g->n);
	for (uint32_t i = 0; i < g->n; i++) {
		zval child;

		ZVAL_OBJ_COPY(&child, g->children[i]);
		add_next_index_zval(return_value, &child);
	}
}

/* Whether a picture under `group`, at any depth, recorded a glyphs call. */
static bool phpdl_group_glyphs(const phpdl_group *group)
{
	for (uint32_t i = 0; i < group->n; i++) {
		zend_object *child = group->children[i];

		if (child->ce == phpdl_ce_DrawPicture) {
			if (phpdl_picture_from(child)->glyphs) {
				return true;
			}
		} else if (phpdl_group_glyphs(phpdl_group_from(child))) {
			return true;
		}
	}
	return false;
}

ZEND_METHOD(DrawGroup, holdsGlyphs)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_BOOL(phpdl_group_glyphs(PHPDL_GROUP()));
}

/* Whether a picture under `group`, at any depth, recorded an image call. */
static bool phpdl_group_images(const phpdl_group *group)
{
	for (uint32_t i = 0; i < group->n; i++) {
		zend_object *child = group->children[i];

		if (child->ce == phpdl_ce_DrawPicture) {
			if (phpdl_picture_from(child)->images) {
				return true;
			}
		} else if (phpdl_group_images(phpdl_group_from(child))) {
			return true;
		}
	}
	return false;
}

ZEND_METHOD(DrawGroup, holdsImages)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_BOOL(phpdl_group_images(PHPDL_GROUP()));
}

ZEND_METHOD(DrawGroup, revision)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG(PHPDL_GROUP()->revision);
}

ZEND_METHOD(DrawGroup, setMatrix)
{
	zend_object *matrix = NULL, *gone;
	phpdl_group *g;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ_OF_CLASS_OR_NULL(matrix, phpdl_ce_DrawMatrix)
	ZEND_PARSE_PARAMETERS_END();

	if (matrix != NULL && !phpdl_operand_ready(matrix)) {
		RETURN_THROWS();
	}
	g = PHPDL_GROUP();
	if (matrix == NULL ? g->matrix == NULL : g->matrix != NULL
			&& dl_matrix_equal(phpdl_matrix_from(matrix)->m, phpdl_matrix_from(g->matrix)->m)) {
		return;
	}
	gone = g->matrix;
	if (matrix != NULL) {
		GC_ADDREF(matrix);
	}
	g->matrix = matrix;
	phpdl_touch(&g->std);
	if (gone != NULL) {
		OBJ_RELEASE(gone);
	}
}

ZEND_METHOD(DrawGroup, matrix)
{
	phpdl_group *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GROUP();
	if (g->matrix == NULL) {
		RETURN_NULL();
	}
	RETURN_OBJ_COPY(g->matrix);
}

ZEND_METHOD(DrawGroup, setClipPath)
{
	zend_object *path = NULL, *kept = NULL, *gone;
	phpdl_group *g;
	bool same;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ_OF_CLASS_OR_NULL(path, phpdl_ce_DrawPath)
	ZEND_PARSE_PARAMETERS_END();

	g = PHPDL_GROUP();
	if (path == NULL) {
		same = g->clip == NULL;
	} else if (g->clip == NULL) {
		same = false;
	} else {
		const dl_geometry *given = &phpdl_path_from(path)->geometry, *held = &phpdl_path_from(g->clip)->geometry;

		same = phpdl_segments_equal(given->kinds, given->nkinds, given->numbers, given->nnumbers,
			held->kinds, held->nkinds, held->numbers, held->nnumbers);
	}
	if (same) {
		return;
	}
	if (path != NULL && (kept = phpdl_path_kept(path)) == NULL) {
		RETURN_THROWS();
	}
	gone = g->clip;
	g->clip = kept;
	phpdl_touch(&g->std);
	if (gone != NULL) {
		OBJ_RELEASE(gone);
	}
}

ZEND_METHOD(DrawGroup, clipPath)
{
	phpdl_group *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GROUP();
	if (g->clip == NULL) {
		RETURN_NULL();
	}
	RETURN_OBJ_COPY(g->clip);
}

ZEND_METHOD(DrawGroup, setOpacity)
{
	double opacity;
	phpdl_group *g;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_DOUBLE(opacity)
	ZEND_PARSE_PARAMETERS_END();

	if (!phpdl_within(opacity, 0.0, 1.0, "opacity")) {
		RETURN_THROWS();
	}
	g = PHPDL_GROUP();
	if (g->opacity == opacity) {
		return;
	}
	g->opacity = opacity;
	phpdl_touch(&g->std);
}

ZEND_METHOD(DrawGroup, opacity)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_DOUBLE(PHPDL_GROUP()->opacity);
}

void phpdl_register_DrawGroup(void)
{
	phpdl_ce_DrawGroup = register_class_DrawGroup();
	phpdl_ce_DrawGroup->create_object = phpdl_group_create;

	memcpy(&phpdl_group_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_group_handlers.offset = XtOffsetOf(phpdl_group, std);
	phpdl_group_handlers.free_obj = phpdl_group_free;
	phpdl_group_handlers.get_gc = phpdl_group_gc;
	phpdl_group_handlers.clone_obj = NULL;
}
