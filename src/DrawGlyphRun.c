/*
 * DrawGlyphRun: a run of glyphs as a recording keeps it, the box around its ink. It never changes.
 */

#include "runtime.h"
#include "../stubs/DrawGlyphRun_arginfo.h"

zend_class_entry *phpdl_ce_DrawGlyphRun;
static zend_object_handlers phpdl_glyph_run_handlers;

static zend_object *phpdl_glyph_run_create(zend_class_entry *ce)
{
	phpdl_glyph_run *g = zend_object_alloc(sizeof(phpdl_glyph_run), ce);

	g->constructed = false;
	g->has_ink = false;
	memset(&g->ink, 0, sizeof(g->ink));
	zend_object_std_init(&g->std, ce);
	object_properties_init(&g->std, ce);
	g->std.handlers = &phpdl_glyph_run_handlers;
	return &g->std;
}

ZEND_METHOD(DrawGlyphRun, __construct)
{
	phpdl_glyph_run *g = phpdl_glyph_run_from(Z_OBJ_P(ZEND_THIS));
	zval *ink = NULL;
	double n[4] = {0.0, 0.0, 0.0, 0.0};

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_ARRAY_OR_NULL(ink)
	ZEND_PARSE_PARAMETERS_END();

	if (ink != NULL) {
		if (!phpdl_numbers_of(ink, n, 4, 0, "ink")) {
			RETURN_THROWS();
		}
		if (n[2] < n[0]) {
			phpdl_refuse(DL_OUT_OF_RANGE, "ink", n[2], "A glyph run's ink box has its x1 at or past its x0 %g, got %g.", n[0], n[2]);
			RETURN_THROWS();
		}
		if (n[3] < n[1]) {
			phpdl_refuse(DL_OUT_OF_RANGE, "ink", n[3], "A glyph run's ink box has its y1 at or past its y0 %g, got %g.", n[1], n[3]);
			RETURN_THROWS();
		}
	}
	if (!phpdl_construct_once(&g->constructed, "DrawGlyphRun")) {
		RETURN_THROWS();
	}
	g->has_ink = ink != NULL;
	g->ink = (dl_box) {n[0], n[1], n[2], n[3]};
}

ZEND_METHOD(DrawGlyphRun, ink)
{
	phpdl_glyph_run *g;

	ZEND_PARSE_PARAMETERS_NONE();

	g = phpdl_glyph_run_from(Z_OBJ_P(ZEND_THIS));
	phpdl_return_box(return_value, g->has_ink, g->ink);
}

void phpdl_register_DrawGlyphRun(void)
{
	phpdl_ce_DrawGlyphRun = register_class_DrawGlyphRun();
	phpdl_ce_DrawGlyphRun->create_object = phpdl_glyph_run_create;

	memcpy(&phpdl_glyph_run_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_glyph_run_handlers.offset = XtOffsetOf(phpdl_glyph_run, std);
	phpdl_glyph_run_handlers.clone_obj = NULL;
}
