/*
 * MuxFormat: how an image's pixels are stored, with the table from color to ink of a palette. It never changes.
 */

#include "runtime.h"
#include "../stubs/MuxFormat_arginfo.h"

zend_class_entry *phpdl_ce_MuxFormat;
static zend_object_handlers phpdl_mux_format_handlers;

static zend_object *phpdl_mux_format_create(zend_class_entry *ce)
{
	phpdl_mux_format *m = zend_object_alloc(sizeof(phpdl_mux_format), ce);

	m->constructed = false;
	memset(&m->format, 0, sizeof(m->format));
	zend_object_std_init(&m->std, ce);
	object_properties_init(&m->std, ce);
	m->std.handlers = &phpdl_mux_format_handlers;
	return &m->std;
}

static void phpdl_mux_format_free(zend_object *object)
{
	px_format_free(&phpdl_mux_format_from(object)->format);
	zend_object_std_dtor(object);
}

const px_format *phpdl_mux_format_of(zend_object *object)
{
	phpdl_mux_format *m = phpdl_mux_format_from(object);

	if (!m->constructed) {
		zend_throw_error(NULL, "The %s was never constructed.", ZSTR_VAL(object->ce->name));
		return NULL;
	}
	return &m->format;
}

/* The inks of a palette list into the format. False, with the refusal thrown, when one is not [int, bool, int]. */
static bool phpdl_read_palette(HashTable *list, px_format *format)
{
	uint32_t count = zend_hash_num_elements(list), place = 0;
	zval *entry;

	if (count > PX_MAX_INKS) {
		phpdl_refuse(DL_BAD_LIST, "palette", (double) count, "palette holds at most %d inks, got %u.", PX_MAX_INKS, count);
		return false;
	}
	ZEND_HASH_FOREACH_VAL(list, entry) {
		zval *rgb, *inverted, *code;

		ZVAL_DEREF(entry);
		rgb = Z_TYPE_P(entry) == IS_ARRAY && zend_hash_num_elements(Z_ARRVAL_P(entry)) == 3 ? zend_hash_index_find_deref(Z_ARRVAL_P(entry), 0) : NULL;
		inverted = rgb != NULL ? zend_hash_index_find_deref(Z_ARRVAL_P(entry), 1) : NULL;
		code = inverted != NULL ? zend_hash_index_find_deref(Z_ARRVAL_P(entry), 2) : NULL;
		if (code == NULL || Z_TYPE_P(rgb) != IS_LONG || (Z_TYPE_P(inverted) != IS_TRUE && Z_TYPE_P(inverted) != IS_FALSE) || Z_TYPE_P(code) != IS_LONG) {
			phpdl_refuse(DL_BAD_LIST, "palette", (double) place, "An ink is [int rgb, bool inverted, int code], at %u.", place);
			return false;
		}
		if (Z_LVAL_P(rgb) < 0 || Z_LVAL_P(rgb) > 0xFFFFFF) {
			phpdl_refuse(DL_BAD_LIST, "palette", (double) place, "palette has an ink's color as 0xRRGGBB, got " ZEND_LONG_FMT " at %u.", Z_LVAL_P(rgb), place);
			return false;
		}
		if (Z_LVAL_P(code) < 0 || Z_LVAL_P(code) > 255) {
			phpdl_refuse(DL_BAD_LIST, "palette", (double) place, "palette has an ink's code 0 to 255, got " ZEND_LONG_FMT " at %u.", Z_LVAL_P(code), place);
			return false;
		}
		format->inks[place].rgb = (uint32_t) Z_LVAL_P(rgb);
		format->inks[place].inverted = Z_TYPE_P(inverted) == IS_TRUE;
		format->inks[place].code = (uint32_t) Z_LVAL_P(code);
		place++;
	} ZEND_HASH_FOREACH_END();
	format->ink_count = (int) count;
	return true;
}

ZEND_METHOD(MuxFormat, __construct)
{
	phpdl_mux_format *m = phpdl_mux_format_from(Z_OBJ_P(ZEND_THIS));
	zend_long parts[6] = {0, PX_BIT_ORDER_MSB, PX_BYTE_ORDER_MSB, PX_CHANNELS_RGB, PX_SCAN_TOP_DOWN, PX_ALPHA_NONE};
	static const char *const names[6] = {"layout", "bitOrder", "byteOrder", "channelOrder", "scan", "alpha"};
	HashTable *palette = NULL;
	px_format format;
	const char *what;
	long value;
	char message[160];
	int problem;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 7)
		Z_PARAM_LONG(parts[0])
		Z_PARAM_OPTIONAL
		Z_PARAM_LONG(parts[1])
		Z_PARAM_LONG(parts[2])
		Z_PARAM_LONG(parts[3])
		Z_PARAM_LONG(parts[4])
		Z_PARAM_LONG(parts[5])
		Z_PARAM_ARRAY_HT(palette)
	ZEND_PARSE_PARAMETERS_END();

	for (int i = 0; i < 6; i++) {
		if (parts[i] < 0 || parts[i] > 10) {
			phpdl_refuse(DL_OUT_OF_RANGE, names[i], (double) parts[i], "%s is none of its constants, got " ZEND_LONG_FMT ".", names[i], parts[i]);
			RETURN_THROWS();
		}
	}
	memset(&format, 0, sizeof(format));
	format.layout = (int) parts[0];
	format.bit_order = (int) parts[1];
	format.byte_order = (int) parts[2];
	format.channel_order = (int) parts[3];
	format.scan = (int) parts[4];
	format.alpha = (int) parts[5];
	if (palette != NULL && !phpdl_read_palette(palette, &format)) {
		RETURN_THROWS();
	}
	problem = px_format_resolve(&format, &what, &value, message, sizeof(message));
	if (problem != PX_FINE) {
		phpdl_refuse(problem == PX_BAD_PALETTE ? DL_BAD_LIST : DL_OUT_OF_RANGE, what, (double) value, "%s", message);
		RETURN_THROWS();
	}
	if (!phpdl_construct_once(&m->constructed, "MuxFormat")) {
		RETURN_THROWS();
	}
	if (!px_format_inks(&format)) {
		zend_error_noreturn(E_ERROR, "Out of memory for a MuxFormat's ink table");
	}
	m->format = format;
}

void phpdl_register_MuxFormat(void)
{
	phpdl_ce_MuxFormat = register_class_MuxFormat();
	phpdl_ce_MuxFormat->create_object = phpdl_mux_format_create;

	memcpy(&phpdl_mux_format_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_mux_format_handlers.offset = XtOffsetOf(phpdl_mux_format, std);
	phpdl_mux_format_handlers.free_obj = phpdl_mux_format_free;
	phpdl_mux_format_handlers.clone_obj = NULL;
}
