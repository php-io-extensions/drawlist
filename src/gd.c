/*
 * mux_gd(): a GdImage's pixels. Read through libgd's header; PHP's gd is asked for the image by the one function it
 * exports for it, found when the module starts, so nothing of gd is linked.
 */

#include "runtime.h"

#ifdef DRAWLIST_GD

#include <dlfcn.h>
#include <gd.h>

static zend_class_entry *phpdl_gd_class;
static gdImagePtr (*phpdl_gd_image_of)(zval *);

bool phpdl_gd_start(void)
{
	phpdl_gd_class = zend_hash_str_find_ptr(CG(class_table), "gdimage", sizeof("gdimage") - 1);
	*(void **) &phpdl_gd_image_of = dlsym(RTLD_DEFAULT, "php_gd_libgdimageptr_from_zval_p");

	return phpdl_gd_class != NULL && phpdl_gd_image_of != NULL;
}

ZEND_FUNCTION(mux_gd)
{
	zval *gd;
	zend_object *to_object;
	const px_format *to;
	gdImagePtr source;
	phpdl_mux_image *image;
	px_image target;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		Z_PARAM_OBJECT_OF_CLASS(gd, phpdl_gd_class)
		Z_PARAM_OBJ_OF_CLASS(to_object, phpdl_ce_MuxFormat)
	ZEND_PARSE_PARAMETERS_END();

	to = phpdl_mux_format_of(to_object);
	if (to == NULL || !phpdl_32_bit(to, "to")) {
		RETURN_THROWS();
	}
	source = phpdl_gd_image_of(gd);
	if (source == NULL) {
		zend_throw_error(NULL, "The GdImage holds no image.");
		RETURN_THROWS();
	}
	if (!source->trueColor) {
		phpdl_refuse(DL_OUT_OF_RANGE, "image", (double) source->colorsTotal, "image is truecolor, got a palette of %d colors.", source->colorsTotal);
		RETURN_THROWS();
	}
	if (!phpdl_within((double) source->sx, 1, PX_MAX_SIDE, "width") || !phpdl_within((double) source->sy, 1, PX_MAX_SIDE, "height")) {
		RETURN_THROWS();
	}
	object_init_ex(return_value, phpdl_ce_MuxImage);
	image = phpdl_mux_image_from(Z_OBJ_P(return_value));
	if (!phpdl_mux_image_allocate(image, to, source->sx, source->sy)) {
		zval_ptr_dtor(return_value);
		ZVAL_UNDEF(return_value);
		RETURN_THROWS();
	}
	target = (px_image) {image->bytes, image->stride, source->sx, source->sy};
	px_from_gd((const int *const *) source->tpixels, to, &target);
}

#endif
