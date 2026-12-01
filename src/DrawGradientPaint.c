/*
 * DrawGradientPaint: colors that change with the position. It never changes.
 */

#include "runtime.h"
#include <math.h>
#include "../stubs/DrawGradientPaint_arginfo.h"

zend_class_entry *phpdl_ce_DrawGradientPaint;
static zend_object_handlers phpdl_gradient_handlers;

static zend_object *phpdl_gradient_create(zend_class_entry *ce)
{
	phpdl_gradient *g = zend_object_alloc(sizeof(phpdl_gradient), ce);

	g->constructed = false;
	g->kind = DL_GRADIENT_LINEAR;
	g->spread = DL_SPREAD_PAD;
	memset(g->geometry, 0, sizeof(g->geometry));
	g->stops = NULL;
	g->nstops = 0;
	zend_object_std_init(&g->std, ce);
	object_properties_init(&g->std, ce);
	g->std.handlers = &phpdl_gradient_handlers;
	return &g->std;
}

static void phpdl_gradient_free(zend_object *object)
{
	phpdl_gradient *g = phpdl_gradient_from(object);

	if (g->stops != NULL) {
		efree(g->stops);
	}
	zend_object_std_dtor(object);
}

static uint32_t phpdl_geometry_count(zend_long kind)
{
	return kind == DL_GRADIENT_LINEAR ? 4 : 3;
}

static bool phpdl_read_geometry(zend_long kind, zval *list, double *geometry)
{
	if (!phpdl_numbers_of(list, geometry, phpdl_geometry_count(kind), 0, "geometry")) {
		return false;
	}
	if (kind == DL_GRADIENT_LINEAR && geometry[0] == geometry[2] && geometry[1] == geometry[3]) {
		phpdl_refuse(DL_OUT_OF_RANGE, "geometry", 0.0, "A linear gradient runs between two points that differ.");
		return false;
	}
	if (kind == DL_GRADIENT_RADIAL && !(geometry[2] > 0.0)) {
		phpdl_refuse(DL_OUT_OF_RANGE, "geometry", geometry[2], "A radial gradient has a radius above 0, got %g.", geometry[2]);
		return false;
	}
	return true;
}

/* The stops of a list, at least one, into *out. False, with the refusal thrown, when one is refused. */
static bool phpdl_read_stops(HashTable *list, double (**out)[5], uint32_t *n)
{
	uint32_t count = zend_hash_num_elements(list), place = 0;
	double (*stops)[5];
	double previous = 0.0;
	zval *entry;

	if (count == 0) {
		phpdl_refuse(DL_BAD_LIST, "stops", 0.0, "A gradient takes at least one stop.");
		return false;
	}
	stops = safe_emalloc(count, sizeof(*stops), 0);
	ZEND_HASH_FOREACH_VAL(list, entry) {
		if (!phpdl_numbers_of(entry, stops[place], 5, place, "stops")) {
			efree(stops);
			return false;
		}
		for (int i = 0; i < 5; i++) {
			if (!phpdl_within(stops[place][i], 0.0, 1.0, "stops")) {
				efree(stops);
				return false;
			}
		}
		if (stops[place][0] < previous) {
			phpdl_refuse(DL_OUT_OF_RANGE, "stops", stops[place][0], "A gradient's offsets do not fall, got %g after %g.", stops[place][0], previous);
			efree(stops);
			return false;
		}
		previous = stops[place][0];
		place++;
	} ZEND_HASH_FOREACH_END();
	*out = stops;
	*n = count;
	return true;
}

ZEND_METHOD(DrawGradientPaint, __construct)
{
	phpdl_gradient *g = phpdl_gradient_from(Z_OBJ_P(ZEND_THIS));
	zend_long kind, spread;
	zval *geometry_list;
	HashTable *stop_list;
	double geometry[4] = {0.0, 0.0, 0.0, 0.0};
	double (*stops)[5];
	uint32_t n;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(4, 4)
		Z_PARAM_LONG(kind)
		Z_PARAM_ARRAY(geometry_list)
		Z_PARAM_ARRAY_HT(stop_list)
		Z_PARAM_LONG(spread)
	ZEND_PARSE_PARAMETERS_END();

	if (!phpdl_code(kind, DL_GRADIENT_RADIAL, "kind")
			|| !phpdl_read_geometry(kind, geometry_list, geometry)
			|| !phpdl_code(spread, DL_SPREAD_REFLECT, "spread")
			|| !phpdl_read_stops(stop_list, &stops, &n)) {
		RETURN_THROWS();
	}
	if (!phpdl_construct_once(&g->constructed, "DrawGradientPaint")) {
		efree(stops);
		RETURN_THROWS();
	}
	g->kind = kind;
	g->spread = spread;
	memcpy(g->geometry, geometry, sizeof(geometry));
	g->stops = stops;
	g->nstops = n;
}

#define PHPDL_GRADIENT() phpdl_gradient_from(Z_OBJ_P(ZEND_THIS))

ZEND_METHOD(DrawGradientPaint, kind)
{
	ZEND_PARSE_PARAMETERS_NONE();

	if (PHPDL_GRADIENT()->kind == DL_GRADIENT_LINEAR) {
		RETURN_STRING("linear");
	}
	RETURN_STRING("radial");
}

ZEND_METHOD(DrawGradientPaint, geometry)
{
	phpdl_gradient *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GRADIENT();
	phpdl_return_numbers(return_value, g->geometry, phpdl_geometry_count(g->kind));
}

ZEND_METHOD(DrawGradientPaint, stops)
{
	phpdl_gradient *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = PHPDL_GRADIENT();
	array_init_size(return_value, g->nstops);
	for (uint32_t i = 0; i < g->nstops; i++) {
		zval stop;

		phpdl_return_numbers(&stop, g->stops[i], 5);
		add_next_index_zval(return_value, &stop);
	}
}

ZEND_METHOD(DrawGradientPaint, spreadCode)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_LONG(PHPDL_GRADIENT()->spread);
}

void phpdl_register_DrawGradientPaint(void)
{
	phpdl_ce_DrawGradientPaint = register_class_DrawGradientPaint();
	phpdl_ce_DrawGradientPaint->create_object = phpdl_gradient_create;

	memcpy(&phpdl_gradient_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_gradient_handlers.offset = XtOffsetOf(phpdl_gradient, std);
	phpdl_gradient_handlers.free_obj = phpdl_gradient_free;
	phpdl_gradient_handlers.clone_obj = NULL;
}
