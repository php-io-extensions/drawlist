/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: aee023545dbede4ca3b6a8f5670a02242f3193d0 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawGradientPaint___construct, 0, 0, 4)
	ZEND_ARG_TYPE_INFO(0, kind, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, geometry, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, stops, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, spread, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGradientPaint_kind, 0, 0, IS_STRING, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGradientPaint_geometry, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawGradientPaint_stops arginfo_class_DrawGradientPaint_geometry

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGradientPaint_spreadCode, 0, 0, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawGradientPaint, __construct);
ZEND_METHOD(DrawGradientPaint, kind);
ZEND_METHOD(DrawGradientPaint, geometry);
ZEND_METHOD(DrawGradientPaint, stops);
ZEND_METHOD(DrawGradientPaint, spreadCode);

static const zend_function_entry class_DrawGradientPaint_methods[] = {
	ZEND_ME(DrawGradientPaint, __construct, arginfo_class_DrawGradientPaint___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGradientPaint, kind, arginfo_class_DrawGradientPaint_kind, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGradientPaint, geometry, arginfo_class_DrawGradientPaint_geometry, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGradientPaint, stops, arginfo_class_DrawGradientPaint_stops, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGradientPaint, spreadCode, arginfo_class_DrawGradientPaint_spreadCode, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawGradientPaint(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawGradientPaint", class_DrawGradientPaint_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
