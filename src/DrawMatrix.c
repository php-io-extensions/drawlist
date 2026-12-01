/*
 * DrawMatrix: six numbers that never change.
 */

#include "runtime.h"
#include "../stubs/DrawMatrix_arginfo.h"

zend_class_entry *phpdl_ce_DrawMatrix;
static zend_object_handlers phpdl_matrix_handlers;

static zend_object *phpdl_matrix_create(zend_class_entry *ce)
{
	phpdl_matrix *m = zend_object_alloc(sizeof(phpdl_matrix), ce);

	m->constructed = false;
	dl_matrix_identity(m->m);
	zend_object_std_init(&m->std, ce);
	object_properties_init(&m->std, ce);
	m->std.handlers = &phpdl_matrix_handlers;
	return &m->std;
}

ZEND_METHOD(DrawMatrix, __construct)
{
	static const char *const names[6] = {"a", "b", "c", "d", "e", "f"};
	phpdl_matrix *m = phpdl_matrix_from(Z_OBJ_P(ZEND_THIS));
	double n[6];

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(6, 6)
		Z_PARAM_DOUBLE(n[0])
		Z_PARAM_DOUBLE(n[1])
		Z_PARAM_DOUBLE(n[2])
		Z_PARAM_DOUBLE(n[3])
		Z_PARAM_DOUBLE(n[4])
		Z_PARAM_DOUBLE(n[5])
	ZEND_PARSE_PARAMETERS_END();

	for (int i = 0; i < 6; i++) {
		if (!phpdl_finite(n[i], names[i])) {
			RETURN_THROWS();
		}
	}
	if (!phpdl_construct_once(&m->constructed, "DrawMatrix")) {
		RETURN_THROWS();
	}
	memcpy(m->m, n, sizeof(n));
}

ZEND_METHOD(DrawMatrix, toArray)
{
	ZEND_PARSE_PARAMETERS_NONE();

	phpdl_return_numbers(return_value, phpdl_matrix_from(Z_OBJ_P(ZEND_THIS))->m, 6);
}

void phpdl_register_DrawMatrix(void)
{
	phpdl_ce_DrawMatrix = register_class_DrawMatrix();
	phpdl_ce_DrawMatrix->create_object = phpdl_matrix_create;

	memcpy(&phpdl_matrix_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_matrix_handlers.offset = XtOffsetOf(phpdl_matrix, std);
	phpdl_matrix_handlers.clone_obj = NULL;
}
