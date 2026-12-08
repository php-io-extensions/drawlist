/*
 * drawlist: a draw list store in C. Paths and their paints, recorded pictures, a
 * tree of groups, and which rects of a tree changed since it was last compared;
 * and pixels muxed from one format to another.
 */

#include "runtime.h"
#include "ext/standard/info.h"
#include <math.h>
#include "../stubs/drawlist_arginfo.h"
#include "../stubs/DrawListException_arginfo.h"
#include "ext/spl/spl_exceptions.h"

zend_class_entry *phpdl_ce_DrawListException;

void phpdl_refuse(zend_long code, const char *what, double value, const char *format, ...)
{
	va_list args;
	zend_string *message;
	zend_object *e;

	va_start(args, format);
	message = zend_vstrpprintf(0, format, args);
	va_end(args);

	e = zend_throw_exception(phpdl_ce_DrawListException, ZSTR_VAL(message), code);
	zend_update_property_string(phpdl_ce_DrawListException, e, "what", sizeof("what") - 1, what);
	zend_update_property_double(phpdl_ce_DrawListException, e, "value", sizeof("value") - 1, value);
	zend_string_release(message);
}

bool phpdl_finite(double number, const char *what)
{
	if (isfinite(number)) {
		return true;
	}
	phpdl_refuse(DL_NOT_FINITE, what, number, "%s is a finite number, got %g.", what, number);
	return false;
}

bool phpdl_within(double number, double low, double high, const char *what)
{
	if (!phpdl_finite(number, what)) {
		return false;
	}
	if (number >= low && number <= high) {
		return true;
	}
	if (isfinite(high)) {
		phpdl_refuse(DL_OUT_OF_RANGE, what, number, "%s is %g to %g, got %g.", what, low, high, number);
	} else {
		phpdl_refuse(DL_OUT_OF_RANGE, what, number, "%s is %g or more, got %g.", what, low, number);
	}
	return false;
}

bool phpdl_code(zend_long code, zend_long last, const char *what)
{
	if (code >= 0 && code <= last) {
		return true;
	}
	phpdl_refuse(DL_OUT_OF_RANGE, what, (double) code, "%s is none of its constants, got " ZEND_LONG_FMT ".", what, code);
	return false;
}

bool phpdl_numbers_of(zval *list, double *out, uint32_t n, uint32_t place, const char *what)
{
	ZVAL_DEREF(list);
	if (Z_TYPE_P(list) != IS_ARRAY || zend_hash_num_elements(Z_ARRVAL_P(list)) != n) {
		phpdl_refuse(DL_BAD_LIST, what, (double) place, "%s takes a list of %u numbers at %u.", what, n, place);
		return false;
	}
	for (uint32_t i = 0; i < n; i++) {
		zval *number = zend_hash_index_find(Z_ARRVAL_P(list), i);

		if (number != NULL) {
			ZVAL_DEREF(number);
		}
		if (number == NULL || (Z_TYPE_P(number) != IS_DOUBLE && Z_TYPE_P(number) != IS_LONG)) {
			phpdl_refuse(DL_BAD_LIST, what, (double) place, "%s takes a list of %u numbers at %u.", what, n, place);
			return false;
		}
		out[i] = Z_TYPE_P(number) == IS_DOUBLE ? Z_DVAL_P(number) : (double) Z_LVAL_P(number);
		if (!phpdl_finite(out[i], what)) {
			return false;
		}
	}
	return true;
}

bool phpdl_construct_once(bool *constructed, const char *class_name)
{
	if (*constructed) {
		zend_throw_error(NULL, "A %s is constructed once.", class_name);
		return false;
	}
	*constructed = true;
	return true;
}

bool phpdl_operand_ready(zend_object *operand)
{
	bool ready = true;

	if (instanceof_function(operand->ce, phpdl_ce_DrawMatrix)) {
		ready = phpdl_matrix_from(operand)->constructed;
	} else if (instanceof_function(operand->ce, phpdl_ce_DrawStrokeStyle)) {
		ready = phpdl_stroke_from(operand)->constructed;
	} else if (instanceof_function(operand->ce, phpdl_ce_DrawSolidPaint)) {
		ready = phpdl_solid_from(operand)->constructed;
	} else if (instanceof_function(operand->ce, phpdl_ce_DrawGradientPaint)) {
		ready = phpdl_gradient_from(operand)->constructed;
	} else if (instanceof_function(operand->ce, phpdl_ce_DrawGlyphRun)) {
		ready = phpdl_glyph_run_from(operand)->constructed;
	} else if (instanceof_function(operand->ce, phpdl_ce_DrawImage)) {
		ready = phpdl_image_from(operand)->constructed;
	}
	if (!ready) {
		zend_throw_error(NULL, "The %s was never constructed.", ZSTR_VAL(operand->ce->name));
	}
	return ready;
}

void phpdl_return_box(zval *return_value, bool has, dl_box box)
{
	const double numbers[4] = {box.x0, box.y0, box.x1, box.y1};

	if (!has) {
		RETURN_NULL();
	}
	phpdl_return_numbers(return_value, numbers, 4);
}

void phpdl_return_numbers(zval *return_value, const double *numbers, uint32_t n)
{
	array_init_size(return_value, n);
	for (uint32_t i = 0; i < n; i++) {
		add_next_index_double(return_value, numbers[i]);
	}
}

PHP_MINIT_FUNCTION(drawlist)
{
	(void) type;

	register_drawlist_symbols(module_number);

	phpdl_ce_DrawListException = register_class_DrawListException(spl_ce_InvalidArgumentException);
	phpdl_register_DrawPath();
	phpdl_register_DrawMatrix();
	phpdl_register_DrawStrokeStyle();
	phpdl_register_DrawSolidPaint();
	phpdl_register_DrawGradientPaint();
	phpdl_register_DrawGlyphRun();
	phpdl_register_DrawImage();
	phpdl_register_DrawRecording();
	phpdl_register_DrawPicture();
	phpdl_register_DrawGroup();
	phpdl_register_DrawComparison();
	phpdl_register_MuxFormat();
	phpdl_register_MuxImage();

#ifdef DRAWLIST_GD
	if (!phpdl_gd_start()) {
		zend_hash_str_del(CG(function_table), "mux_gd", sizeof("mux_gd") - 1);
	}
#endif

	return SUCCESS;
}

PHP_RINIT_FUNCTION(drawlist)
{
	(void) type;
	(void) module_number;
#if defined(COMPILE_DL_DRAWLIST) && defined(ZTS)
	ZEND_TSRMLS_CACHE_UPDATE();
#endif
	return SUCCESS;
}

PHP_MINFO_FUNCTION(drawlist)
{
	(void) zend_module;

	php_info_print_table_start();
	php_info_print_table_row(2, "drawlist support", "enabled");
	php_info_print_table_row(2, "Version", PHP_DRAWLIST_VERSION);
	php_info_print_table_end();
}

static const zend_module_dep drawlist_deps[] = {
	ZEND_MOD_REQUIRED("spl")
	ZEND_MOD_OPTIONAL("gd")
	ZEND_MOD_END
};

zend_module_entry drawlist_module_entry = {
	STANDARD_MODULE_HEADER_EX,
	NULL,
	drawlist_deps,
	"drawlist",
	ext_functions,
	PHP_MINIT(drawlist),
	NULL,
	PHP_RINIT(drawlist),
	NULL,
	PHP_MINFO(drawlist),
	PHP_DRAWLIST_VERSION,
	STANDARD_MODULE_PROPERTIES
};

#ifdef COMPILE_DL_DRAWLIST
# ifdef ZTS
ZEND_TSRMLS_CACHE_DEFINE()
# endif
ZEND_GET_MODULE(drawlist)
#endif
