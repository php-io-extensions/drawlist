/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: 7b968b68d0f058f0b4b10140c907f48690799287 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawImage___construct, 0, 0, 2)
	ZEND_ARG_TYPE_INFO(0, width, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, height, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawImage_size, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawImage, __construct);
ZEND_METHOD(DrawImage, size);

static const zend_function_entry class_DrawImage_methods[] = {
	ZEND_ME(DrawImage, __construct, arginfo_class_DrawImage___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawImage, size, arginfo_class_DrawImage_size, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawImage(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawImage", class_DrawImage_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
