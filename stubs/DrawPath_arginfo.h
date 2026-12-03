/* This is a generated file, edit the .stub.php file instead.
 * Stub hash: 8cac8b7accf411107324dc9f20e318d881a94906 */

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_moveTo, 0, 2, IS_STATIC, 0)
	ZEND_ARG_TYPE_INFO(0, x, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, y, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawPath_lineTo arginfo_class_DrawPath_moveTo

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_quadTo, 0, 4, IS_STATIC, 0)
	ZEND_ARG_TYPE_INFO(0, cx, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, cy, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, x, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, y, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_cubicTo, 0, 6, IS_STATIC, 0)
	ZEND_ARG_TYPE_INFO(0, c1x, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, c1y, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, c2x, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, c2y, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, x, IS_DOUBLE, 0)
	ZEND_ARG_TYPE_INFO(0, y, IS_DOUBLE, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_close, 0, 0, IS_STATIC, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_ops, 0, 0, IS_ARRAY, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_bounds, 0, 0, IS_ARRAY, 1)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawPath_rect arginfo_class_DrawPath_bounds

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_recorded, 0, 0, _IS_BOOL, 0)
ZEND_END_ARG_INFO()

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_kindsAddress, 0, 0, IS_LONG, 0)
ZEND_END_ARG_INFO()

#define arginfo_class_DrawPath_kindCount arginfo_class_DrawPath_kindsAddress

#define arginfo_class_DrawPath_numbersAddress arginfo_class_DrawPath_kindsAddress

#define arginfo_class_DrawPath_numberCount arginfo_class_DrawPath_kindsAddress

ZEND_BEGIN_ARG_WITH_RETURN_TYPE_INFO_EX(arginfo_class_DrawPath_refuseChange, 0, 0, IS_VOID, 0)
ZEND_END_ARG_INFO()

ZEND_METHOD(DrawPath, moveTo);
ZEND_METHOD(DrawPath, lineTo);
ZEND_METHOD(DrawPath, quadTo);
ZEND_METHOD(DrawPath, cubicTo);
ZEND_METHOD(DrawPath, close);
ZEND_METHOD(DrawPath, ops);
ZEND_METHOD(DrawPath, bounds);
ZEND_METHOD(DrawPath, rect);
ZEND_METHOD(DrawPath, recorded);
ZEND_METHOD(DrawPath, kindsAddress);
ZEND_METHOD(DrawPath, kindCount);
ZEND_METHOD(DrawPath, numbersAddress);
ZEND_METHOD(DrawPath, numberCount);
ZEND_METHOD(DrawPath, refuseChange);

static const zend_function_entry class_DrawPath_methods[] = {
	ZEND_ME(DrawPath, moveTo, arginfo_class_DrawPath_moveTo, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, lineTo, arginfo_class_DrawPath_lineTo, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, quadTo, arginfo_class_DrawPath_quadTo, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, cubicTo, arginfo_class_DrawPath_cubicTo, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, close, arginfo_class_DrawPath_close, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, ops, arginfo_class_DrawPath_ops, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, bounds, arginfo_class_DrawPath_bounds, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, rect, arginfo_class_DrawPath_rect, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, recorded, arginfo_class_DrawPath_recorded, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, kindsAddress, arginfo_class_DrawPath_kindsAddress, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, kindCount, arginfo_class_DrawPath_kindCount, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, numbersAddress, arginfo_class_DrawPath_numbersAddress, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, numberCount, arginfo_class_DrawPath_numberCount, ZEND_ACC_PUBLIC)
	ZEND_ME(DrawPath, refuseChange, arginfo_class_DrawPath_refuseChange, ZEND_ACC_PROTECTED)
	ZEND_FE_END
};

static zend_class_entry *register_class_DrawPath(void)
{
	zend_class_entry ce, *class_entry;

	INIT_CLASS_ENTRY(ce, "DrawPath", class_DrawPath_methods);
	class_entry = zend_register_internal_class_with_flags(&ce, NULL, ZEND_ACC_NO_DYNAMIC_PROPERTIES|ZEND_ACC_NOT_SERIALIZABLE);

	return class_entry;
}
