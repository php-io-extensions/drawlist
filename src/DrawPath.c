/*
 * DrawPath: a path built in the store. Its segments are two blocks: a byte for
 * each segment's kind, and the segments' numbers as doubles.
 */

#include "runtime.h"
#include "zend_interfaces.h"
#include <math.h>
#include "../stubs/DrawPath_arginfo.h"

zend_class_entry *phpdl_ce_DrawPath;
static zend_object_handlers phpdl_path_handlers;

/* ---------------------------------------------------------------- the two blocks */

/* How many numbers a segment of this kind has. */
static int phpdl_count(uint8_t kind)
{
	switch (kind) {
		case 'M':
		case 'L':
			return 2;
		case 'Q':
			return 4;
		case 'C':
			return 6;
		default:
			return 0;
	}
}

bool phpdl_segments_equal(const uint8_t *akinds, uint32_t ankinds, const double *anumbers, uint32_t annumbers,
	const uint8_t *bkinds, uint32_t bnkinds, const double *bnumbers, uint32_t bnnumbers)
{
	return ankinds == bnkinds && annumbers == bnnumbers
		&& (ankinds == 0 || memcmp(akinds, bkinds, ankinds) == 0)
		&& (annumbers == 0 || memcmp(anumbers, bnumbers, (size_t) annumbers * sizeof(double)) == 0);
}

/* Room for `more` items after `used` in a block that is `inline_block` or an allocation; the block, perhaps moved. */
static void *phpdl_block_grow(void *block, void *inline_block, uint32_t used, uint32_t *room, uint32_t more, size_t size)
{
	uint32_t grown;

	if (used + more <= *room) {
		return block;
	}
	grown = *room * 2 + more;
	if (block == inline_block) {
		block = safe_emalloc(grown, size, 0);
		memcpy(block, inline_block, (size_t) used * size);
	} else {
		block = safe_erealloc(block, grown, size, 0);
	}
	*room = grown;
	return block;
}

/* One segment at the end, its points joined to the box. */
static void phpdl_geometry_segment(dl_geometry *g, uint8_t kind, const double *numbers, int n)
{
	g->kinds = phpdl_block_grow(g->kinds, g->first_kinds, g->nkinds, &g->kinds_room, 1, sizeof(uint8_t));
	g->kinds[g->nkinds++] = kind;
	if (n > 0) {
		g->numbers = phpdl_block_grow(g->numbers, g->first_numbers, g->nnumbers, &g->numbers_room, (uint32_t) n, sizeof(double));
		memcpy(g->numbers + g->nnumbers, numbers, (size_t) n * sizeof(double));
		g->nnumbers += (uint32_t) n;
	}
	for (int i = 0; i + 1 < n; i += 2) {
		dl_box_point(&g->box, &g->has_box, numbers[i], numbers[i + 1]);
	}
}

/* Where the builder stands after a segment of this kind ending at (x, y). */
static void phpdl_path_stand(phpdl_path *p, char kind, double x, double y)
{
	if (kind == 'Z') {
		p->current[0] = p->start[0];
		p->current[1] = p->start[1];
		p->closed = true;
		return;
	}
	p->current[0] = x;
	p->current[1] = y;
	p->has_current = true;
	p->closed = false;
	if (kind == 'M') {
		p->start[0] = x;
		p->start[1] = y;
	}
}

/* ---------------------------------------------------------------- the object */

static zend_object *phpdl_path_create(zend_class_entry *ce)
{
	phpdl_path *p = zend_object_alloc(sizeof(phpdl_path), ce);

	p->geometry.kinds = p->geometry.first_kinds;
	p->geometry.numbers = p->geometry.first_numbers;
	p->geometry.nkinds = p->geometry.nnumbers = 0;
	p->geometry.kinds_room = DL_PATH_INLINE_KINDS;
	p->geometry.numbers_room = DL_PATH_INLINE_NUMBERS;
	p->geometry.has_box = false;
	p->start[0] = p->start[1] = p->current[0] = p->current[1] = 0.0;
	p->has_current = false;
	p->closed = false;
	p->frozen = false;
	p->snapshot = NULL;
	zend_object_std_init(&p->std, ce);
	object_properties_init(&p->std, ce);
	p->std.handlers = &phpdl_path_handlers;
	return &p->std;
}

static void phpdl_path_forget(phpdl_path *p)
{
	zend_object *snapshot = p->snapshot;

	if (snapshot != NULL) {
		p->snapshot = NULL;
		OBJ_RELEASE(snapshot);
	}
}

static void phpdl_path_free(zend_object *object)
{
	phpdl_path *p = phpdl_path_from(object);

	phpdl_path_forget(p);
	if (p->geometry.kinds != p->geometry.first_kinds) {
		efree(p->geometry.kinds);
	}
	if (p->geometry.numbers != p->geometry.first_numbers) {
		efree(p->geometry.numbers);
	}
	zend_object_std_dtor(object);
}

static HashTable *phpdl_path_gc(zend_object *object, zval **table, int *count)
{
	phpdl_path *p = phpdl_path_from(object);
	zend_get_gc_buffer *buffer = zend_get_gc_buffer_create();
	HashTable *properties;

	if (p->snapshot != NULL) {
		zend_get_gc_buffer_add_obj(buffer, p->snapshot);
	}
	properties = phpdl_properties_gc(object, buffer);
	zend_get_gc_buffer_use(buffer, table, count);
	return properties;
}

/* Gives `copy` the values `path`, an object of the same class, has in its declared properties. */
static void phpdl_copy_declared(zend_object *copy, zend_object *path)
{
	for (int i = 0; i < path->ce->default_properties_count; i++) {
		zval *from = &path->properties_table[i];
		zval *to = &copy->properties_table[i];

		zval_ptr_dtor(to);
		if (Z_ISREF_P(from)) {
			ZVAL_COPY(to, Z_REFVAL_P(from));
			Z_PROP_FLAG_P(to) = Z_PROP_FLAG_P(from);
		} else {
			ZVAL_COPY_VALUE_PROP(to, from);
			Z_TRY_ADDREF_P(to);
		}
	}
}

zend_object *phpdl_path_kept(zend_object *path)
{
	phpdl_path *p = phpdl_path_from(path), *copy;
	zval made;

	if (p->frozen) {
		GC_ADDREF(path);
		return path;
	}
	if (p->snapshot == NULL) {
		if (object_init_ex(&made, path->ce) != SUCCESS) {
			return NULL;
		}
		copy = phpdl_path_from(Z_OBJ(made));
		dl_geometry *to = &copy->geometry;
		const dl_geometry *from = &p->geometry;

		to->kinds = phpdl_block_grow(to->kinds, to->first_kinds, 0, &to->kinds_room, from->nkinds, sizeof(uint8_t));
		to->numbers = phpdl_block_grow(to->numbers, to->first_numbers, 0, &to->numbers_room, from->nnumbers, sizeof(double));
		if (from->nkinds > 0) {
			memcpy(to->kinds, from->kinds, from->nkinds);
		}
		if (from->nnumbers > 0) {
			memcpy(to->numbers, from->numbers, (size_t) from->nnumbers * sizeof(double));
		}
		to->nkinds = from->nkinds;
		to->nnumbers = from->nnumbers;
		to->has_box = from->has_box;
		to->box = from->box;
		copy->frozen = true;
		phpdl_copy_declared(Z_OBJ(made), path);
		p->snapshot = Z_OBJ(made);
	}
	GC_ADDREF(p->snapshot);
	return p->snapshot;
}

/* ---------------------------------------------------------------- building */

/*
 * A segment was added to a recorded copy: its refuseChange() is asked to throw, which a subclass
 * may do in its own way. One that returns is followed by the store's own Error. The caller adds
 * nothing either way.
 */
static void phpdl_path_refuse_change(zend_object *object)
{
	zend_function *refuse = zend_hash_str_find_ptr(&object->ce->function_table, ZEND_STRL("refusechange"));

	zend_call_known_instance_method_with_0_params(refuse, object, NULL);
	if (!EG(exception)) {
		zend_throw_error(NULL, "A recorded path does not change.");
	}
}

/*
 * The path a segment is about to be added to, with its numbers checked: finite, in the order of
 * the arguments. NULL, with the Error or the refusal thrown, otherwise.
 */
static phpdl_path *phpdl_path_open(zend_object *object, const double *numbers, const char *const *names, int n)
{
	phpdl_path *p = phpdl_path_from(object);

	if (p->frozen) {
		phpdl_path_refuse_change(object);
		return NULL;
	}
	for (int i = 0; i < n; i++) {
		if (!isfinite(numbers[i])) {
			phpdl_refuse(DL_NOT_FINITE, names[i], numbers[i], "A path takes finite numbers.");
			return NULL;
		}
	}
	return p;
}

/* Before a segment that goes on from the current point: there is one, and after a close a new subpath starts. */
static bool phpdl_path_continue(phpdl_path *p, const char *method)
{
	if (!p->has_current) {
		phpdl_refuse(DL_NO_START, method, 0.0, "A path starts with moveTo().");
		return false;
	}
	if (p->closed) {
		phpdl_geometry_segment(&p->geometry, 'M', p->start, 2);
		p->closed = false;
	}
	return true;
}

static void phpdl_path_append(phpdl_path *p, char kind, const double *numbers, int n)
{
	phpdl_path_forget(p);
	phpdl_geometry_segment(&p->geometry, kind, numbers, n);
	phpdl_path_stand(p, kind, n > 0 ? numbers[n - 2] : 0.0, n > 0 ? numbers[n - 1] : 0.0);
}

ZEND_METHOD(DrawPath, moveTo)
{
	static const char *const names[2] = {"x", "y"};
	double n[2];
	phpdl_path *p;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		Z_PARAM_DOUBLE(n[0])
		Z_PARAM_DOUBLE(n[1])
	ZEND_PARSE_PARAMETERS_END();

	if ((p = phpdl_path_open(Z_OBJ_P(ZEND_THIS), n, names, 2)) == NULL) {
		RETURN_THROWS();
	}
	phpdl_path_append(p, 'M', n, 2);
	RETURN_OBJ_COPY(Z_OBJ_P(ZEND_THIS));
}

ZEND_METHOD(DrawPath, lineTo)
{
	static const char *const names[2] = {"x", "y"};
	double n[2];
	phpdl_path *p;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		Z_PARAM_DOUBLE(n[0])
		Z_PARAM_DOUBLE(n[1])
	ZEND_PARSE_PARAMETERS_END();

	if ((p = phpdl_path_open(Z_OBJ_P(ZEND_THIS), n, names, 2)) == NULL || !phpdl_path_continue(p, "lineTo")) {
		RETURN_THROWS();
	}
	phpdl_path_append(p, 'L', n, 2);
	RETURN_OBJ_COPY(Z_OBJ_P(ZEND_THIS));
}

ZEND_METHOD(DrawPath, quadTo)
{
	static const char *const names[4] = {"cx", "cy", "x", "y"};
	double n[4];
	phpdl_path *p;

	ZEND_PARSE_PARAMETERS_START(4, 4)
		Z_PARAM_DOUBLE(n[0])
		Z_PARAM_DOUBLE(n[1])
		Z_PARAM_DOUBLE(n[2])
		Z_PARAM_DOUBLE(n[3])
	ZEND_PARSE_PARAMETERS_END();

	if ((p = phpdl_path_open(Z_OBJ_P(ZEND_THIS), n, names, 4)) == NULL || !phpdl_path_continue(p, "quadTo")) {
		RETURN_THROWS();
	}
	phpdl_path_append(p, 'Q', n, 4);
	RETURN_OBJ_COPY(Z_OBJ_P(ZEND_THIS));
}

ZEND_METHOD(DrawPath, cubicTo)
{
	static const char *const names[6] = {"c1x", "c1y", "c2x", "c2y", "x", "y"};
	double n[6];
	phpdl_path *p;

	ZEND_PARSE_PARAMETERS_START(6, 6)
		Z_PARAM_DOUBLE(n[0])
		Z_PARAM_DOUBLE(n[1])
		Z_PARAM_DOUBLE(n[2])
		Z_PARAM_DOUBLE(n[3])
		Z_PARAM_DOUBLE(n[4])
		Z_PARAM_DOUBLE(n[5])
	ZEND_PARSE_PARAMETERS_END();

	if ((p = phpdl_path_open(Z_OBJ_P(ZEND_THIS), n, names, 6)) == NULL || !phpdl_path_continue(p, "cubicTo")) {
		RETURN_THROWS();
	}
	phpdl_path_append(p, 'C', n, 6);
	RETURN_OBJ_COPY(Z_OBJ_P(ZEND_THIS));
}

ZEND_METHOD(DrawPath, close)
{
	phpdl_path *p;

	ZEND_PARSE_PARAMETERS_NONE();

	if ((p = phpdl_path_open(Z_OBJ_P(ZEND_THIS), NULL, NULL, 0)) == NULL) {
		RETURN_THROWS();
	}
	if (p->has_current && !p->closed) {
		phpdl_path_append(p, 'Z', NULL, 0);
	}
	RETURN_OBJ_COPY(Z_OBJ_P(ZEND_THIS));
}

ZEND_METHOD(DrawPath, refuseChange)
{
	(void) return_value;

	ZEND_PARSE_PARAMETERS_NONE();

	zend_throw_error(NULL, "A recorded path does not change.");
}

ZEND_METHOD(DrawPath, ops)
{
	const dl_geometry *g;
	uint32_t at = 0;

	ZEND_PARSE_PARAMETERS_NONE();

	g = &phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry;
	array_init_size(return_value, g->nkinds);
	for (uint32_t i = 0; i < g->nkinds; i++) {
		uint8_t kind = g->kinds[i];
		int numbers = phpdl_count(kind);
		zval segment, name;

		array_init_size(&segment, (uint32_t) numbers + 1);
		ZVAL_CHAR(&name, kind);
		zend_hash_next_index_insert_new(Z_ARRVAL(segment), &name);
		for (int n = 0; n < numbers; n++) {
			add_next_index_double(&segment, g->numbers[at++]);
		}
		add_next_index_zval(return_value, &segment);
	}
}

ZEND_METHOD(DrawPath, bounds)
{
	const dl_geometry *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = &phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry;
	phpdl_return_box(return_value, g->has_box, g->box);
}

/*
 * Whether the path is one closed axis-aligned rectangle: M, three or four L and an optional Z, a
 * fourth L returning to the M's point, and its four edges alternately level and upright, none of
 * them without length.
 */
static bool phpdl_path_rect(const dl_geometry *g, dl_box *rect)
{
	const double *n = g->numbers;
	uint32_t lines = 0;
	bool level[4], upright[4];

	if (g->nkinds == 0 || g->kinds[0] != 'M') {
		return false;
	}
	while (1 + lines < g->nkinds && g->kinds[1 + lines] == 'L') {
		lines++;
	}
	if (lines < 3 || lines > 4) {
		return false;
	}
	if (1 + lines < g->nkinds && (g->kinds[1 + lines] != 'Z' || 2 + lines != g->nkinds)) {
		return false;
	}
	if (lines == 4 && (n[8] != n[0] || n[9] != n[1])) {
		return false;
	}
	for (int i = 0; i < 4; i++) {
		const double *from = n + 2 * i, *to = n + 2 * ((i + 1) % 4);

		level[i] = from[1] == to[1] && from[0] != to[0];
		upright[i] = from[0] == to[0] && from[1] != to[1];
	}
	if (!(level[0] && upright[1] && level[2] && upright[3]) && !(upright[0] && level[1] && upright[2] && level[3])) {
		return false;
	}
	/* The first and third corners are diagonally opposite. */
	rect->x0 = fmin(n[0], n[4]);
	rect->y0 = fmin(n[1], n[5]);
	rect->x1 = fmax(n[0], n[4]);
	rect->y1 = fmax(n[1], n[5]);
	return true;
}

ZEND_METHOD(DrawPath, rect)
{
	dl_box rect = {0};
	bool is;

	ZEND_PARSE_PARAMETERS_NONE();

	is = phpdl_path_rect(&phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry, &rect);
	phpdl_return_box(return_value, is, rect);
}

ZEND_METHOD(DrawPath, recorded)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_BOOL(phpdl_path_from(Z_OBJ_P(ZEND_THIS))->frozen);
}

ZEND_METHOD(DrawPath, kindsAddress)
{
	const dl_geometry *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = &phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry;
	RETURN_LONG(g->nkinds == 0 ? 0 : (zend_long) (uintptr_t) g->kinds);
}

ZEND_METHOD(DrawPath, kindCount)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG((zend_long) phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry.nkinds);
}

ZEND_METHOD(DrawPath, numbersAddress)
{
	const dl_geometry *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = &phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry;
	RETURN_LONG(g->nnumbers == 0 ? 0 : (zend_long) (uintptr_t) g->numbers);
}

ZEND_METHOD(DrawPath, numberCount)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG((zend_long) phpdl_path_from(Z_OBJ_P(ZEND_THIS))->geometry.nnumbers);
}

void phpdl_register_DrawPath(void)
{
	phpdl_ce_DrawPath = register_class_DrawPath();
	phpdl_ce_DrawPath->create_object = phpdl_path_create;

	memcpy(&phpdl_path_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_path_handlers.offset = XtOffsetOf(phpdl_path, std);
	phpdl_path_handlers.free_obj = phpdl_path_free;
	phpdl_path_handlers.get_gc = phpdl_path_gc;
	phpdl_path_handlers.clone_obj = NULL;
}
