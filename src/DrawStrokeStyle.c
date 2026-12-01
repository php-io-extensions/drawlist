/*
 * DrawStrokeStyle: how a path is stroked. It never changes.
 */

#include "runtime.h"
#include <math.h>
#include "../stubs/DrawStrokeStyle_arginfo.h"

zend_class_entry *phpdl_ce_DrawStrokeStyle;
static zend_object_handlers phpdl_stroke_handlers;

static zend_object *phpdl_stroke_create(zend_class_entry *ce)
{
	phpdl_stroke *s = zend_object_alloc(sizeof(phpdl_stroke), ce);

	s->constructed = false;
	s->cap = DL_CAP_BUTT;
	s->join = DL_JOIN_MITER;
	s->width = s->miter_limit = s->dash_offset = s->reach = 0.0;
	s->dashes = NULL;
	s->ndashes = 0;
	zend_object_std_init(&s->std, ce);
	object_properties_init(&s->std, ce);
	s->std.handlers = &phpdl_stroke_handlers;
	return &s->std;
}

static void phpdl_stroke_free(zend_object *object)
{
	phpdl_stroke *s = phpdl_stroke_from(object);

	if (s->dashes != NULL) {
		efree(s->dashes);
	}
	zend_object_std_dtor(object);
}

/* The dashes of a list, into *out (NULL for none). False, with the refusal thrown, when one is refused. */
static bool phpdl_read_dashes(HashTable *list, double **out, uint32_t *n)
{
	uint32_t count = zend_hash_num_elements(list), place = 0;
	double *dashes = count == 0 ? NULL : safe_emalloc(count, sizeof(double), 0);
	zval *entry;

	ZEND_HASH_FOREACH_VAL(list, entry) {
		ZVAL_DEREF(entry);
		if (Z_TYPE_P(entry) != IS_DOUBLE && Z_TYPE_P(entry) != IS_LONG) {
			phpdl_refuse(DL_BAD_LIST, "dashes", (double) place, "A dash is a number, at %u.", place);
			efree(dashes);
			return false;
		}
		dashes[place] = Z_TYPE_P(entry) == IS_DOUBLE ? Z_DVAL_P(entry) : (double) Z_LVAL_P(entry);
		if (!phpdl_within(dashes[place], 0.0, INFINITY, "dashes")) {
			efree(dashes);
			return false;
		}
		place++;
	} ZEND_HASH_FOREACH_END();
	*out = dashes;
	*n = count;
	return true;
}

ZEND_METHOD(DrawStrokeStyle, __construct)
{
	phpdl_stroke *s = phpdl_stroke_from(Z_OBJ_P(ZEND_THIS));
	double width, miter_limit, dash_offset, reach, *dashes;
	zend_long cap, join;
	HashTable *list;
	uint32_t n;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(7, 7)
		Z_PARAM_DOUBLE(width)
		Z_PARAM_LONG(cap)
		Z_PARAM_LONG(join)
		Z_PARAM_DOUBLE(miter_limit)
		Z_PARAM_ARRAY_HT(list)
		Z_PARAM_DOUBLE(dash_offset)
		Z_PARAM_DOUBLE(reach)
	ZEND_PARSE_PARAMETERS_END();

	if (!phpdl_within(width, 0.0, INFINITY, "width")
			|| !phpdl_code(cap, DL_CAP_SQUARE, "cap")
			|| !phpdl_code(join, DL_JOIN_BEVEL, "join")
			|| !phpdl_within(miter_limit, 1.0, INFINITY, "miterLimit")
			|| !phpdl_finite(dash_offset, "dashOffset")
			|| !phpdl_within(reach, 0.0, INFINITY, "reach")
			|| !phpdl_read_dashes(list, &dashes, &n)) {
		RETURN_THROWS();
	}
	if (!phpdl_construct_once(&s->constructed, "DrawStrokeStyle")) {
		if (dashes != NULL) {
			efree(dashes);
		}
		RETURN_THROWS();
	}
	s->width = width;
	s->cap = cap;
	s->join = join;
	s->miter_limit = miter_limit;
	s->dash_offset = dash_offset;
	s->reach = reach;
	s->dashes = dashes;
	s->ndashes = n;
}

#define PHPDL_STROKE() phpdl_stroke_from(Z_OBJ_P(ZEND_THIS))

ZEND_METHOD(DrawStrokeStyle, width)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_DOUBLE(PHPDL_STROKE()->width);
}

ZEND_METHOD(DrawStrokeStyle, capCode)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG(PHPDL_STROKE()->cap);
}

ZEND_METHOD(DrawStrokeStyle, joinCode)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG(PHPDL_STROKE()->join);
}

ZEND_METHOD(DrawStrokeStyle, miterLimit)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_DOUBLE(PHPDL_STROKE()->miter_limit);
}

ZEND_METHOD(DrawStrokeStyle, dashes)
{
	ZEND_PARSE_PARAMETERS_NONE();

	phpdl_return_numbers(return_value, PHPDL_STROKE()->dashes, PHPDL_STROKE()->ndashes);
}

ZEND_METHOD(DrawStrokeStyle, dashOffset)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_DOUBLE(PHPDL_STROKE()->dash_offset);
}

ZEND_METHOD(DrawStrokeStyle, reach)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_DOUBLE(PHPDL_STROKE()->reach);
}

void phpdl_register_DrawStrokeStyle(void)
{
	phpdl_ce_DrawStrokeStyle = register_class_DrawStrokeStyle();
	phpdl_ce_DrawStrokeStyle->create_object = phpdl_stroke_create;

	memcpy(&phpdl_stroke_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_stroke_handlers.offset = XtOffsetOf(phpdl_stroke, std);
	phpdl_stroke_handlers.free_obj = phpdl_stroke_free;
	phpdl_stroke_handlers.clone_obj = NULL;
}
