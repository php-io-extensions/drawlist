/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: bb13ce3edd56d46dc47591edd89056a18246c134 */

ZEND_BEGIN_ARG_INFO_EX(arginfo_class_DrawStrokeStyle___construct, 0, 0, 7)
	ZEND_ARG_TYPE_INFO(0, width, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, cap, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, join, IS_LONG, 0)
	ZEND_ARG_TYPE_INFO(0, miterLimit, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, dashes, IS_ARRAY, 0)
	ZEND_ARG_TYPE_INFO(0, dashOffset, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, reach, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawStrokeStyle_width, 0, 0, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawStrokeStyle_capCode, 0, 0, IS_LONG, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawStrokeStyle_joinCode arginfo_class_DrawStrokeStyle_capCode

#define arginfo_class_DrawStrokeStyle_miterLimit arginfo_class_DrawStrokeStyle_width

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawStrokeStyle_dashes, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawStrokeStyle_dashOffset arginfo_class_DrawStrokeStyle_width

#define arginfo_class_DrawStrokeStyle_reach arginfo_class_DrawStrokeStyle_width

ZEND_METHOD(DrawStrokeStyle, __construct);
ZEND_METHOD(DrawStrokeStyle, width);
ZEND_METHOD(DrawStrokeStyle, capCode);
ZEND_METHOD(DrawStrokeStyle, joinCode);
ZEND_METHOD(DrawStrokeStyle, miterLimit);
ZEND_METHOD(DrawStrokeStyle, dashes);
ZEND_METHOD(DrawStrokeStyle, dashOffset);
ZEND_METHOD(DrawStrokeStyle, reach);

static const zend_function_entry class_DrawStrokeStyle_methods[] = {
	ZEND_ME(DrawStrokeStyle, __construct, arginfo_class_DrawStrokeStyle___construct, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, width, arginfo_class_DrawStrokeStyle_width, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, capCode, arginfo_class_DrawStrokeStyle_capCode, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, joinCode, arginfo_class_DrawStrokeStyle_joinCode, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, miterLimit, arginfo_class_DrawStrokeStyle_miterLimit, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, dashes, arginfo_class_DrawStrokeStyle_dashes, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, dashOffset, arginfo_class_DrawStrokeStyle_dashOffset, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawStrokeStyle, reach, arginfo_class_DrawStrokeStyle_reach, ZEND_ACC_PUBLIC)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawStrokeStyle(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawStrokeStyle", class_DrawStrokeStyle_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
