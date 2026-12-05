/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: f4c47c0302b8e49ba03c9ffe44ccf94c36330c23 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawGlyphRun___construct, 0, 0, 1)
	ZEND_ARG_TYPE_INFO(0, ink, IS_ARRAY, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGlyphRun_ink, 0, 0, IS_ARRAY, 1)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawGlyphRun, __construct);
ZEND_METHOD(DrawGlyphRun, ink);

static const zend_function_entry class_DrawGlyphRun_methods[] = {
	ZEND_ME(DrawGlyphRun, __construct, arginfo_class_DrawGlyphRun___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGlyphRun, ink, arginfo_class_DrawGlyphRun_ink, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawGlyphRun(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawGlyphRun", class_DrawGlyphRun_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
