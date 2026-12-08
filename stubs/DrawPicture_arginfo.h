/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: f72333e5dd3f680455e29e12baab56c34743fb18 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawPicture___construct, 0, 0, 1)
	ZEND_ARG_OBJ_INFO(0, recording, DrawRecording, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPicture_replay, 0, 1, IS_VOID, 0)
	ZEND_ARG_TYPE_INFO(0, reader, IS_OBJECT, 0)
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, nonZero, IS_MIXED, 0, "DRAW_FILL_NON_ZERO")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, evenOdd, IS_MIXED, 0, "DRAW_FILL_EVEN_ODD")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, glyphs, _IS_BOOL, 0, "true")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, images, _IS_BOOL, 0, "true")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, smooth, IS_MIXED, 0, "DRAW_SAMPLING_SMOOTH")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, nearest, IS_MIXED, 0, "DRAW_SAMPLING_NEAREST")
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPicture_holdsGlyphs, 0, 0, _IS_BOOL, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawPicture_holdsImages arginfo_class_DrawPicture_holdsGlyphs

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPicture_box, 0, 0, IS_ARRAY, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_OBJ_INFO_EX(arginfo_class_DrawPicture_holder, 0, 0, DrawGroup, 1)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawPicture, __construct);
ZEND_METHOD(DrawPicture, replay);
ZEND_METHOD(DrawPicture, holdsGlyphs);
ZEND_METHOD(DrawPicture, holdsImages);
ZEND_METHOD(DrawPicture, box);
ZEND_METHOD(DrawPicture, holder);

static const zend_function_entry class_DrawPicture_methods[] = {
	ZEND_ME(DrawPicture, __construct, arginfo_class_DrawPicture___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPicture, replay, arginfo_class_DrawPicture_replay, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPicture, holdsGlyphs, arginfo_class_DrawPicture_holdsGlyphs, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPicture, holdsImages, arginfo_class_DrawPicture_holdsImages, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPicture, box, arginfo_class_DrawPicture_box, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPicture, holder, arginfo_class_DrawPicture_holder, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawPicture(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawPicture", class_DrawPicture_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_FINAL|ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
