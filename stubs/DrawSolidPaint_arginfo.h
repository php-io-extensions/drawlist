/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: a541e608757595437c315975e873bc256b6b7ee5 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawSolidPaint___construct, 0, 0, 4)
	ZEND_ARG_TYPE_INFO(0, red, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, green, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, blue, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, alpha, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawSolidPaint_components, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawSolidPaint, __construct);
ZEND_METHOD(DrawSolidPaint, components);

static const zend_function_entry class_DrawSolidPaint_methods[] = {
	ZEND_ME(DrawSolidPaint, __construct, arginfo_class_DrawSolidPaint___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawSolidPaint, components, arginfo_class_DrawSolidPaint_components, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawSolidPaint(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawSolidPaint", class_DrawSolidPaint_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
