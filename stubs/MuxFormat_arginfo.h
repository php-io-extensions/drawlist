/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: e6fe769d9582e3e59034e711a4299f61bb21bad9 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_MuxFormat___construct, 0, 0, 1)
	ZEND_ARG_TYPE_INFO(0, layout, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, bitOrder, IS_LONG, 0, "MUX_BIT_ORDER_MSB")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, byteOrder, IS_LONG, 0, "MUX_BYTE_ORDER_MSB")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, channelOrder, IS_LONG, 0, "MUX_CHANNELS_RGB")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, scan, IS_LONG, 0, "MUX_SCAN_TOP_DOWN")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, alpha, IS_LONG, 0, "MUX_ALPHA_NONE")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, palette, IS_ARRAY, 0, "[]")
ZEND_END_ARG_INFO()

ZEND_METHOD(MuxFormat, __construct);

static const zend_function_entry class_MuxFormat_methods[] = {
	ZEND_ME(MuxFormat, __construct, arginfo_class_MuxFormat___construct, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_MuxFormat(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "MuxFormat", class_MuxFormat_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
