/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: a11b595ce5b00c1f429269faa7e62ef0f6a06629 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawMatrix___construct, 0, 0, 6)
	ZEND_ARG_TYPE_INFO(0, a, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, b, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, c, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, d, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, e, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, f, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawMatrix_toArray, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawMatrix, __construct);
ZEND_METHOD(DrawMatrix, toArray);

static const zend_function_entry class_DrawMatrix_methods[] = {
	ZEND_ME(DrawMatrix, __construct, arginfo_class_DrawMatrix___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawMatrix, toArray, arginfo_class_DrawMatrix_toArray, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawMatrix(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawMatrix", class_DrawMatrix_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
