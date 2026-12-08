/*
 * mux_rects(), mux_convert(), mux_pixel() and mux_fill(): the calls over memory at an address. Every argument is checked here, so
 * the pixel core is handed only what it can act on.
 */

#include "runtime.h"

/* An image of a format at an address: the address not 0, the size 1 to PX_MAX_SIDE, the stride at least a row. */
static bool phpdl_image_of(const px_format *format, zend_long address, zend_long stride, zend_long width, zend_long height,
	const char *address_name, const char *stride_name, px_image *image)
{
	if (address == 0) {
		phpdl_refuse(DL_OUT_OF_RANGE, address_name, 0.0, "%s is not 0.", address_name);
		return false;
	}
	if (!phpdl_within((double) width, 1, PX_MAX_SIDE, "width") || !phpdl_within((double) height, 1, PX_MAX_SIDE, "height")) {
		return false;
	}
	if (stride < 0 || (size_t) stride < px_row_bytes(format, (int) width)) {
		phpdl_refuse(DL_OUT_OF_RANGE, stride_name, (double) stride, "%s is at least %zu for this format and width, got " ZEND_LONG_FMT ".",
			stride_name, px_row_bytes(format, (int) width), stride);
		return false;
	}
	image->bytes = (uint8_t *) (uintptr_t) address;
	image->stride = (size_t) stride;
	image->width = (int) width;
	image->height = (int) height;
	return true;
}

/* A rect [x, y, width, height] of ints, inside the image and not empty. False, with the refusal, otherwise. */
static bool phpdl_rect_of(zval *entry, int width, int height, const char *what, uint32_t place, px_rect *rect)
{
	zend_long n[4];

	ZVAL_DEREF(entry);
	if (Z_TYPE_P(entry) != IS_ARRAY || zend_hash_num_elements(Z_ARRVAL_P(entry)) != 4) {
		phpdl_refuse(DL_BAD_LIST, what, (double) place, "A rect is [int x, int y, int width, int height], at %u.", place);
		return false;
	}
	for (int i = 0; i < 4; i++) {
		zval *number = zend_hash_index_find_deref(Z_ARRVAL_P(entry), (zend_ulong) i);

		if (number == NULL || Z_TYPE_P(number) != IS_LONG) {
			phpdl_refuse(DL_BAD_LIST, what, (double) place, "A rect is [int x, int y, int width, int height], at %u.", place);
			return false;
		}
		n[i] = Z_LVAL_P(number);
	}
	if (n[0] < 0 || n[1] < 0 || n[2] < 1 || n[3] < 1 || n[2] > width || n[3] > height || n[0] > width - n[2] || n[1] > height - n[3]) {
		phpdl_refuse(DL_OUT_OF_RANGE, what, (double) place, "A rect lies inside the %d by %d image and is not empty, got ["
			ZEND_LONG_FMT ", " ZEND_LONG_FMT ", " ZEND_LONG_FMT ", " ZEND_LONG_FMT "] at %u.", width, height, n[0], n[1], n[2], n[3], place);
		return false;
	}
	*rect = (px_rect) {(int) n[0], (int) n[1], (int) n[2], (int) n[3]};
	return true;
}

ZEND_FUNCTION(mux_rects)
{
	zend_object *from_object, *to_object;
	zend_long from_address, from_stride, to_address, to_stride, width, height, dither;
	HashTable *list;
	const px_format *from, *to;
	px_image source, target;
	px_rect *rects, *written;
	uint32_t count, place = 0;
	size_t written_count;
	int32_t *carry;
	zval *entry;

	ZEND_PARSE_PARAMETERS_START(10, 10)
		Z_PARAM_OBJ_OF_CLASS(from_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(from_address)
		Z_PARAM_LONG(from_stride)
		Z_PARAM_OBJ_OF_CLASS(to_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(to_address)
		Z_PARAM_LONG(to_stride)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
		Z_PARAM_ARRAY_HT(list)
		Z_PARAM_LONG(dither)
	ZEND_PARSE_PARAMETERS_END();

	from = phpdl_mux_format_of(from_object);
	to = from == NULL ? NULL : phpdl_mux_format_of(to_object);
	if (to == NULL
			|| !phpdl_image_of(from, from_address, from_stride, width, height, "fromAddress", "fromStride", &source)
			|| !phpdl_image_of(to, to_address, to_stride, width, height, "toAddress", "toStride", &target)
			|| !phpdl_code(dither, PX_DITHER_DIFFUSED, "dither")) {
		RETURN_THROWS();
	}
	count = zend_hash_num_elements(list);
	rects = safe_emalloc(count + 1, sizeof(px_rect), 0);
	written = safe_emalloc(count + 1, sizeof(px_rect), 0);
	ZEND_HASH_FOREACH_VAL(list, entry) {
		if (!phpdl_rect_of(entry, (int) width, (int) height, "rects", place, &rects[place])) {
			efree(rects);
			efree(written);
			RETURN_THROWS();
		}
		place++;
	} ZEND_HASH_FOREACH_END();

	carry = dither == PX_DITHER_DIFFUSED ? safe_emalloc(PX_CARRY(width), sizeof(int32_t), 0) : NULL;
	px_mux(from, &source, to, &target, rects, count, (int) dither, carry, written, &written_count);
	if (carry != NULL) {
		efree(carry);
	}

	array_init_size(return_value, (uint32_t) written_count);
	for (size_t i = 0; i < written_count; i++) {
		zval rect;

		array_init_size(&rect, 4);
		add_next_index_long(&rect, written[i].x);
		add_next_index_long(&rect, written[i].y);
		add_next_index_long(&rect, written[i].width);
		add_next_index_long(&rect, written[i].height);
		add_next_index_zval(return_value, &rect);
	}
	efree(rects);
	efree(written);
}

bool phpdl_32_bit(const px_format *format, const char *what)
{
	if (format->layout == PX_LAYOUT_RGBA8888) {
		return true;
	}
	phpdl_refuse(DL_OUT_OF_RANGE, what, (double) format->layout, "%s is a 32-bit format, got layout %d.", what, format->layout);
	return false;
}

ZEND_FUNCTION(mux_convert)
{
	zend_object *from_object, *to_object;
	zend_long address, stride, width, height;
	zval *rect_list;
	const px_format *from, *to;
	px_image source, target;
	px_rect rect;
	phpdl_mux_image *image;

	ZEND_PARSE_PARAMETERS_START(7, 7)
		Z_PARAM_OBJ_OF_CLASS(from_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(address)
		Z_PARAM_LONG(stride)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
		Z_PARAM_ARRAY(rect_list)
		Z_PARAM_OBJ_OF_CLASS(to_object, phpdl_ce_MuxFormat)
	ZEND_PARSE_PARAMETERS_END();

	from = phpdl_mux_format_of(from_object);
	to = from == NULL ? NULL : phpdl_mux_format_of(to_object);
	if (to == NULL || !phpdl_32_bit(from, "from") || !phpdl_32_bit(to, "to")
			|| !phpdl_image_of(from, address, stride, width, height, "address", "stride", &source)
			|| !phpdl_rect_of(rect_list, (int) width, (int) height, "rect", 0, &rect)) {
		RETURN_THROWS();
	}
	object_init_ex(return_value, phpdl_ce_MuxImage);
	image = phpdl_mux_image_from(Z_OBJ_P(return_value));
	if (!phpdl_mux_image_allocate(image, to, rect.width, rect.height)) {
		zval_ptr_dtor(return_value);
		ZVAL_UNDEF(return_value);
		RETURN_THROWS();
	}
	target = (px_image) {image->bytes, image->stride, rect.width, rect.height};
	px_convert(from, &source, rect, to, &target);
}

ZEND_FUNCTION(mux_pixel)
{
	zend_object *format_object;
	zend_long address, stride, width, height, x, y;
	const px_format *format;
	px_image image;

	ZEND_PARSE_PARAMETERS_START(7, 7)
		Z_PARAM_OBJ_OF_CLASS(format_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(address)
		Z_PARAM_LONG(stride)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
		Z_PARAM_LONG(x)
		Z_PARAM_LONG(y)
	ZEND_PARSE_PARAMETERS_END();

	format = phpdl_mux_format_of(format_object);
	if (format == NULL || !phpdl_image_of(format, address, stride, width, height, "address", "stride", &image)
			|| !phpdl_within((double) x, 0, (double) (width - 1), "x") || !phpdl_within((double) y, 0, (double) (height - 1), "y")) {
		RETURN_THROWS();
	}
	RETURN_LONG((zend_long) px_pixel(format, &image, (int) x, (int) y));
}

ZEND_FUNCTION(mux_fill)
{
	zend_object *format_object;
	zend_long address, stride, width, height, rgba;
	zval *rect_list;
	const px_format *format;
	px_image image;
	px_rect rect;

	ZEND_PARSE_PARAMETERS_START(7, 7)
		Z_PARAM_OBJ_OF_CLASS(format_object, phpdl_ce_MuxFormat)
		Z_PARAM_LONG(address)
		Z_PARAM_LONG(stride)
		Z_PARAM_LONG(width)
		Z_PARAM_LONG(height)
		Z_PARAM_ARRAY(rect_list)
		Z_PARAM_LONG(rgba)
	ZEND_PARSE_PARAMETERS_END();

	format = phpdl_mux_format_of(format_object);
	if (format == NULL || !phpdl_image_of(format, address, stride, width, height, "address", "stride", &image)
			|| !phpdl_rect_of(rect_list, (int) width, (int) height, "rect", 0, &rect)
			|| !phpdl_within((double) rgba, 0, 4294967295.0, "rgba")) {
		RETURN_THROWS();
	}
	px_fill(format, &image, rect, (uint32_t) rgba);
}
