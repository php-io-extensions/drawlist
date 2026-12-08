/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: d3868468901afd4e624145b787efcf34b41fe225 */

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_attach, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_TYPE_MASK(0, child, DrawGroup|DrawPicture, 0, NULL)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_detach, 0, 1, _IS_BOOL, 0)
	ZEND_ARG_OBJ_TYPE_MASK(0, child, DrawGroup|DrawPicture, 0, NULL)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_OBJ_INFO_EX(arginfo_class_DrawGroup_holder, 0, 0, DrawGroup, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_children, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_holdsGlyphs, 0, 0, _IS_BOOL, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawGroup_holdsImages arginfo_class_DrawGroup_holdsGlyphs

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_revision, 0, 0, IS_LONG, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_setMatrix, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, matrix, DrawMatrix, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_OBJ_INFO_EX(arginfo_class_DrawGroup_matrix, 0, 0, DrawMatrix, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_setClipPath, 0, 1, IS_VOID, 0)
	ZEND_ARG_OBJ_INFO(0, path, DrawPath, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_OBJ_INFO_EX(arginfo_class_DrawGroup_clipPath, 0, 0, DrawPath, 1)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_setOpacity, 0, 1, IS_VOID, 0)
	ZEND_ARG_TYPE_INFO(0, opacity, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawGroup_opacity, 0, 0, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawGroup, attach);
ZEND_METHOD(DrawGroup, detach);
ZEND_METHOD(DrawGroup, holder);
ZEND_METHOD(DrawGroup, children);
ZEND_METHOD(DrawGroup, holdsGlyphs);
ZEND_METHOD(DrawGroup, holdsImages);
ZEND_METHOD(DrawGroup, revision);
ZEND_METHOD(DrawGroup, setMatrix);
ZEND_METHOD(DrawGroup, matrix);
ZEND_METHOD(DrawGroup, setClipPath);
ZEND_METHOD(DrawGroup, clipPath);
ZEND_METHOD(DrawGroup, setOpacity);
ZEND_METHOD(DrawGroup, opacity);

static const zend_function_entry class_DrawGroup_methods[] = {
	ZEND_ME(DrawGroup, attach, arginfo_class_DrawGroup_attach, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, detach, arginfo_class_DrawGroup_detach, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, holder, arginfo_class_DrawGroup_holder, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, children, arginfo_class_DrawGroup_children, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, holdsGlyphs, arginfo_class_DrawGroup_holdsGlyphs, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, holdsImages, arginfo_class_DrawGroup_holdsImages, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, revision, arginfo_class_DrawGroup_revision, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, setMatrix, arginfo_class_DrawGroup_setMatrix, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, matrix, arginfo_class_DrawGroup_matrix, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, setClipPath, arginfo_class_DrawGroup_setClipPath, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, clipPath, arginfo_class_DrawGroup_clipPath, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, setOpacity, arginfo_class_DrawGroup_setOpacity, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawGroup, opacity, arginfo_class_DrawGroup_opacity, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawGroup(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawGroup", class_DrawGroup_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_FINAL|ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
