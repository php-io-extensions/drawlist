/*
 * DrawSolidPaint: one color. It never changes.
 */

#include "runtime.h"
#include "../stubs/DrawSolidPaint_arginfo.h"

zend_class_entry *phpdl_ce_DrawSolidPaint;
static zend_object_handlers phpdl_solid_handlers;

static zend_object *phpdl_solid_create(zend_class_entry *ce)
{
	phpdl_solid *s = zend_object_alloc(sizeof(phpdl_solid), ce);

	s->constructed = false;
	memset(s->c, 0, sizeof(s->c));
	zend_object_std_init(&s->std, ce);
	object_properties_init(&s->std, ce);
	s->std.handlers = &phpdl_solid_handlers;
	return &s->std;
}

ZEND_METHOD(DrawSolidPaint, __construct)
{
	static const char *const names[4] = {"red", "green", "blue", "alpha"};
	phpdl_solid *s = phpdl_solid_from(Z_OBJ_P(ZEND_THIS));
	double c[4];

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(4, 4)
		Z_PARAM_DOUBLE(c[0])
		Z_PARAM_DOUBLE(c[1])
		Z_PARAM_DOUBLE(c[2])
		Z_PARAM_DOUBLE(c[3])
	ZEND_PARSE_PARAMETERS_END();

	for (int i = 0; i < 4; i++) {
		if (!phpdl_within(c[i], 0.0, 1.0, names[i])) {
			RETURN_THROWS();
		}
	}
	if (!phpdl_construct_once(&s->constructed, "DrawSolidPaint")) {
		RETURN_THROWS();
	}
	memcpy(s->c, c, sizeof(c));
}

ZEND_METHOD(DrawSolidPaint, components)
{
	ZEND_PARSE_PARAMETERS_NONE();

	phpdl_return_numbers(return_value, phpdl_solid_from(Z_OBJ_P(ZEND_THIS))->c, 4);
}

void phpdl_register_DrawSolidPaint(void)
{
	phpdl_ce_DrawSolidPaint = register_class_DrawSolidPaint();
	phpdl_ce_DrawSolidPaint->create_object = phpdl_solid_create;

	memcpy(&phpdl_solid_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_solid_handlers.offset = XtOffsetOf(phpdl_solid, std);
	phpdl_solid_handlers.clone_obj = NULL;
}
