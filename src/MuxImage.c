/*
 * MuxImage: zeroed memory for an image of a format and a size, freed with the object.
 */

#include "runtime.h"
#include "../stubs/MuxImage_arginfo.h"
#include <stdlib.h>

zend_class_entry *phpdl_ce_MuxImage;
static zend_object_handlers phpdl_mux_image_handlers;

static zend_object *phpdl_mux_image_create(zend_class_entry *ce)
{
	phpdl_mux_image *m = zend_object_alloc(sizeof(phpdl_mux_image), ce);

	m->constructed = false;
	m->bytes = NULL;
	m->stride = m->size = 0;
	zend_object_std_init(&m->std, ce);
	object_properties_init(&m->std, ce);
	m->std.handlers = &phpdl_mux_image_handlers;
	return &m->std;
}

static void phpdl_mux_image_free(zend_object *object)
{
	phpdl_mux_image *m = phpdl_mux_image_from(object);

	if (m->bytes != NULL) {
		free(m->bytes);
	}
	zend_object_std_dtor(object);
}

bool phpdl_mux_image_allocate(phpdl_mux_image *m, const px_format *format, int width, int height)
{
	size_t stride = px_row_bytes(format, width), size = px_size(format, stride, width, height);

	m->bytes = calloc(1, size);
	if (m->bytes == NULL) {
		phpdl_refuse(DL_NO_MEMORY, "size", (double) size, "There is no memory for an image of %d by %d, %zu bytes.", width, height, size);
		return false;
	}
	m->stride = stride;
	m->size = size;
	m->constructed = true;
	return true;
}

/* The image, or NULL with the Error thrown when its constructor never ran. */
static phpdl_mux_image *phpdl_mux_image_ready(zend_object *object)
{
	phpdl_mux_image *m = phpdl_mux_image_from(object);

	if (!m->constructed) {
		zend_throw_error(NULL, "The %s was never constructed.", ZSTR_VAL(object->ce->name));
		return NULL;
	}
	return m;
}

ZEND_METHOD(MuxImage, __construct)
{
	phpdl_mux_image *m = phpdl_mux_image_from(Z_OBJ_P(ZEND_THIS));
	zend_object *format_object;
	const px_format *format;
	zend_long width, height;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		Z_PARAM_OBJ_OF_CLASS(format_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
	ZEND_PARSE_PARAMETERS_END();

	format = phpdl_mux_format_of(format_object);
	if (format == NULL || !phpdl_within((double) width, 1, PX_MAX_SIDE, "width") || !phpdl_within((double) height, 1, PX_MAX_SIDE, "height")) {
		RETURN_THROWS();
	}
	if (!phpdl_construct_once(&m->constructed, "MuxImage")) {
		RETURN_THROWS();
	}
	if (!phpdl_mux_image_allocate(m, format, (int) width, (int) height)) {
		m->constructed = false;
		RETURN_THROWS();
	}
}

ZEND_METHOD(MuxImage, address)
{
	phpdl_mux_image *m;

	ZEND_PARSE_PARAMETERS_NONE();

	m = phpdl_mux_image_ready(Z_OBJ_P(ZEND_THIS));
	if (m == NULL) {
		RETURN_THROWS();
	}
	RETURN_LONG((zend_long) (uintptr_t) m->bytes);
}

ZEND_METHOD(MuxImage, stride)
{
	phpdl_mux_image *m;

	ZEND_PARSE_PARAMETERS_NONE();

	m = phpdl_mux_image_ready(Z_OBJ_P(ZEND_THIS));
	if (m == NULL) {
		RETURN_THROWS();
	}
	RETURN_LONG((zend_long) m->stride);
}

ZEND_METHOD(MuxImage, size)
{
	phpdl_mux_image *m;

	ZEND_PARSE_PARAMETERS_NONE();

	m = phpdl_mux_image_ready(Z_OBJ_P(ZEND_THIS));
	if (m == NULL) {
		RETURN_THROWS();
	}
	RETURN_LONG((zend_long) m->size);
}

void phpdl_register_MuxImage(void)
{
	phpdl_ce_MuxImage = register_class_MuxImage();
	phpdl_ce_MuxImage->create_object = phpdl_mux_image_create;

	memcpy(&phpdl_mux_image_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_mux_image_handlers.offset = XtOffsetOf(phpdl_mux_image, std);
	phpdl_mux_image_handlers.free_obj = phpdl_mux_image_free;
	phpdl_mux_image_handlers.clone_obj = NULL;
}
