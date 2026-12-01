/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: 022df95bccfdcf331032bc430f9e83756fd8271c */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawComparison___construct, 0, 0, 1)
	ZEND_ARG_OBJ_INFO(0, root, DrawGroup, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawComparison_differences, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawComparison, __construct);
ZEND_METHOD(DrawComparison, differences);

static const zend_function_entry class_DrawComparison_methods[] = {
	ZEND_ME(DrawComparison, __construct, arginfo_class_DrawComparison___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawComparison, differences, arginfo_class_DrawComparison_differences, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawComparison(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawComparison", class_DrawComparison_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_FINAL|ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
