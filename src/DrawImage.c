/*
 * DrawImage: an image as a recording keeps it, its size in pixels. It never changes.
 */

#include "runtime.h"
#include "../stubs/DrawImage_arginfo.h"

zend_class_entry *phpdl_ce_DrawImage;
static zend_object_handlers phpdl_image_handlers;

static zend_object *phpdl_image_create(zend_class_entry *ce)
{
	phpdl_image *i = zend_object_alloc(sizeof(phpdl_image), ce);

	i->constructed = false;
	i->width = 0;
	i->height = 0;
	zend_object_std_init(&i->std, ce);
	object_properties_init(&i->std, ce);
	i->std.handlers = &phpdl_image_handlers;
	return &i->std;
}

ZEND_METHOD(DrawImage, __construct)
{
	phpdl_image *i = phpdl_image_from(Z_OBJ_P(ZEND_THIS));
	zend_long width, height;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
	ZEND_PARSE_PARAMETERS_END();

	if (width < 1) {
		phpdl_refuse(DL_OUT_OF_RANGE, "width", (double) width, "width is 1 or more, got " ZEND_LONG_FMT ".", width);
		RETURN_THROWS();
	}
	if (height < 1) {
		phpdl_refuse(DL_OUT_OF_RANGE, "height", (double) height, "height is 1 or more, got " ZEND_LONG_FMT ".", height);
		RETURN_THROWS();
	}
	if (!phpdl_construct_once(&i->constructed, "DrawImage")) {
		RETURN_THROWS();
	}
	i->width = width;
	i->height = height;
}

ZEND_METHOD(DrawImage, size)
{
	phpdl_image *i;

	ZEND_PARSE_PARAMETERS_NONE();

	i = phpdl_image_from(Z_OBJ_P(ZEND_THIS));
	array_init_size(return_value, 2);
	add_next_index_long(return_value, i->width);
	add_next_index_long(return_value, i->height);
}

void phpdl_register_DrawImage(void)
{
	phpdl_ce_DrawImage = register_class_DrawImage();
	phpdl_ce_DrawImage->create_object = phpdl_image_create;

	memcpy(&phpdl_image_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_image_handlers.offset = XtOffsetOf(phpdl_image, std);
	phpdl_image_handlers.clone_obj = NULL;
}
