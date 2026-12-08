/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: 4a616233661e18842d9a92b41947d20fb4f99b0d */

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_fill, 0, 3, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, path, DrawPath, 0)
	ZEND_ARG_OBJ_TYPE_MASK(0, paint, DrawSolidPaint|DrawGradientPaint, 0, NULL)
	ZEND_ARG_TYPE_INFO(0, rule, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_stroke, 0, 3, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, path, DrawPath, 0)
	ZEND_ARG_OBJ_TYPE_MASK(0, paint, DrawSolidPaint|DrawGradientPaint, 0, NULL)
	ZEND_ARG_OBJ_INFO(0, style, DrawStrokeStyle, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_glyphs, 0, 2, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, run, DrawGlyphRun, 0)
	ZEND_ARG_OBJ_TYPE_MASK(0, paint, DrawSolidPaint|DrawGradientPaint, 0, NULL)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_image, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, image, DrawImage, 0)
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, opacity, IS_DOUBLE, 0, "1.0")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, sampling, IS_LONG, 1, "null")
	ZEND_ARG_TYPE_INFO_WITH_DEFAULT_VALUE(0, part, IS_ARRAY, 1, "null")
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_save, 0, 0, IS_VOID, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawRecording_restore arginfo_class_DrawRecording_save

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_transform, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, matrix, DrawMatrix, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawRecording_clip, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, path, DrawPath, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawRecording, fill);
ZEND_METHOD(DrawRecording, stroke);
ZEND_METHOD(DrawRecording, glyphs);
ZEND_METHOD(DrawRecording, image);
ZEND_METHOD(DrawRecording, save);
ZEND_METHOD(DrawRecording, restore);
ZEND_METHOD(DrawRecording, transform);
ZEND_METHOD(DrawRecording, clip);

static const zend_function_entry class_DrawRecording_methods[] = {
	ZEND_ME(DrawRecording, fill, arginfo_class_DrawRecording_fill, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, stroke, arginfo_class_DrawRecording_stroke, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, glyphs, arginfo_class_DrawRecording_glyphs, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, image, arginfo_class_DrawRecording_image, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, save, arginfo_class_DrawRecording_save, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, restore, arginfo_class_DrawRecording_restore, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, transform, arginfo_class_DrawRecording_transform, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawRecording, clip, arginfo_class_DrawRecording_clip, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawRecording(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawRecording", class_DrawRecording_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_FINAL|ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
