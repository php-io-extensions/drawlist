/*
 * DrawRecording: the calls of a picture, in order, with their operands.
 */

#include "runtime.h"
#include "../stubs/DrawRecording_arginfo.h"

zend_class_entry *phpdl_ce_DrawRecording;
static zend_object_handlers phpdl_recording_handlers;

static void phpdl_release(zend_object *operand)
{
	if (operand != NULL) {
		OBJ_RELEASE(operand);
	}
}

void phpdl_calls_free(dl_calls *calls)
{
	dl_calls gone = *calls;

	memset(calls, 0, sizeof(*calls));
	for (uint32_t i = 0; i < gone.n; i++) {
		phpdl_release(gone.v[i].value);
		phpdl_release(gone.v[i].paint);
		phpdl_release(gone.v[i].style);
		if (gone.v[i].placing != NULL) {
			efree(gone.v[i].placing);
		}
	}
	if (gone.v != NULL) {
		efree(gone.v);
	}
}

void phpdl_calls_gc(zend_get_gc_buffer *buffer, const dl_calls *calls)
{
	for (uint32_t i = 0; i < calls->n; i++) {
		const dl_call *call = &calls->v[i];

		if (call->value != NULL) {
			zend_get_gc_buffer_add_obj(buffer, call->value);
		}
		if (call->paint != NULL) {
			zend_get_gc_buffer_add_obj(buffer, call->paint);
		}
		if (call->style != NULL) {
			zend_get_gc_buffer_add_obj(buffer, call->style);
		}
	}
}

static zend_object *phpdl_recording_create(zend_class_entry *ce)
{
	phpdl_recording *r = zend_object_alloc(sizeof(phpdl_recording), ce);

	memset(&r->calls, 0, sizeof(r->calls));
	r->spent = false;
	zend_object_std_init(&r->std, ce);
	object_properties_init(&r->std, ce);
	r->std.handlers = &phpdl_recording_handlers;
	return &r->std;
}

static void phpdl_recording_free(zend_object *object)
{
	phpdl_recording *r = phpdl_recording_from(object);

	phpdl_calls_free(&r->calls);
	zend_object_std_dtor(object);
}

static HashTable *phpdl_recording_gc(zend_object *object, zval **table, int *count)
{
	phpdl_recording *r = phpdl_recording_from(object);
	zend_get_gc_buffer *buffer = zend_get_gc_buffer_create();

	phpdl_calls_gc(buffer, &r->calls);
	zend_get_gc_buffer_use(buffer, table, count);
	return zend_std_get_properties(object);
}

/* The recording a method was called on, or NULL with an Error thrown when it is spent. */
static phpdl_recording *phpdl_open(zend_object *object)
{
	phpdl_recording *r = phpdl_recording_from(object);

	if (r->spent) {
		zend_throw_error(NULL, "A DrawRecording is spent once a DrawPicture has taken its calls.");
		return NULL;
	}
	return r;
}

/* A new call of this kind at the end, with no operand yet. */
static dl_call *phpdl_add(dl_calls *calls, uint8_t kind)
{
	dl_call *call;

	if (calls->n == calls->cap) {
		calls->cap = calls->cap == 0 ? 8 : calls->cap * 2;
		calls->v = safe_erealloc(calls->v, calls->cap, sizeof(dl_call), 0);
	}
	call = &calls->v[calls->n++];
	call->kind = kind;
	call->rule = DL_FILL_NON_ZERO;
	call->value = NULL;
	call->paint = NULL;
	call->style = NULL;
	call->placing = NULL;
	return call;
}

/* True when the object is a paint; otherwise a TypeError for the second argument. */
static bool phpdl_is_paint(zend_object *paint)
{
	if (instanceof_function(paint->ce, phpdl_ce_DrawSolidPaint) || instanceof_function(paint->ce, phpdl_ce_DrawGradientPaint)) {
		return phpdl_operand_ready(paint);
	}
	zend_argument_type_error(2, "must be of type DrawSolidPaint|DrawGradientPaint, %s given", ZSTR_VAL(paint->ce->name));
	return false;
}

ZEND_METHOD(DrawRecording, fill)
{
	zend_object *given, *paint, *path;
	zend_long rule;
	phpdl_recording *r;
	dl_call *call;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		Z_PARAM_OBJ_OF_CLASS(given, phpdl_ce_DrawPath)
		Z_PARAM_OBJ(paint)
		Z_PARAM_LONG(rule)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL
			|| !phpdl_is_paint(paint)
			|| !phpdl_code(rule, DL_FILL_EVEN_ODD, "rule")
			|| (path = phpdl_path_kept(given)) == NULL) {
		RETURN_THROWS();
	}
	call = phpdl_add(&r->calls, DL_FILL);
	call->value = path;
	call->paint = paint;
	GC_ADDREF(paint);
	call->rule = (uint8_t) rule;
}

ZEND_METHOD(DrawRecording, stroke)
{
	zend_object *given, *paint, *style, *path;
	phpdl_recording *r;
	dl_call *call;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(3, 3)
		Z_PARAM_OBJ_OF_CLASS(given, phpdl_ce_DrawPath)
		Z_PARAM_OBJ(paint)
		Z_PARAM_OBJ_OF_CLASS(style, phpdl_ce_DrawStrokeStyle)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL
			|| !phpdl_is_paint(paint)
			|| !phpdl_operand_ready(style)
			|| (path = phpdl_path_kept(given)) == NULL) {
		RETURN_THROWS();
	}
	call = phpdl_add(&r->calls, DL_STROKE);
	call->value = path;
	call->paint = paint;
	GC_ADDREF(paint);
	call->style = style;
	GC_ADDREF(style);
}

ZEND_METHOD(DrawRecording, glyphs)
{
	zend_object *run, *paint;
	phpdl_recording *r;
	dl_call *call;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(2, 2)
		Z_PARAM_OBJ_OF_CLASS(run, phpdl_ce_DrawGlyphRun)
		Z_PARAM_OBJ(paint)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL
			|| !phpdl_operand_ready(run)
			|| !phpdl_is_paint(paint)) {
		RETURN_THROWS();
	}
	call = phpdl_add(&r->calls, DL_GLYPHS);
	call->value = run;
	GC_ADDREF(run);
	call->paint = paint;
	GC_ADDREF(paint);
}

/*
 * The part of an image a list names, into out. False, with the refusal thrown, when it is not four ints in order or
 * not a rect of at least one pixel inside the image.
 */
static bool phpdl_part_of(HashTable *list, const phpdl_image *image, zend_long out[4])
{
	if (zend_hash_num_elements(list) != 4) {
		phpdl_refuse(DL_BAD_LIST, "part", (double) zend_hash_num_elements(list), "part takes a list of 4 ints, got %u.",
			zend_hash_num_elements(list));
		return false;
	}
	for (uint32_t i = 0; i < 4; i++) {
		zval *number = zend_hash_index_find(list, i);

		if (number != NULL) {
			ZVAL_DEREF(number);
		}
		if (number == NULL || Z_TYPE_P(number) != IS_LONG) {
			phpdl_refuse(DL_BAD_LIST, "part", (double) i, "part takes a list of 4 ints, got %s at %u.",
				number == NULL ? "nothing" : zend_zval_value_name(number), i);
			return false;
		}
		out[i] = Z_LVAL_P(number);
	}
	/* One axis at a time, with no sum of the caller's numbers: x and width, then y and height. */
	for (uint32_t axis = 0; axis < 2; axis++) {
		const zend_long size = axis == 0 ? image->width : image->height;
		zend_long bad;

		if (out[axis] < 0 || out[axis] >= size) {
			bad = out[axis];
		} else if (out[axis + 2] < 1 || out[axis + 2] > size - out[axis]) {
			bad = out[axis + 2];
		} else {
			continue;
		}
		phpdl_refuse(DL_OUT_OF_RANGE, "part", (double) bad,
			"part [" ZEND_LONG_FMT ", " ZEND_LONG_FMT ", " ZEND_LONG_FMT ", " ZEND_LONG_FMT "] is not inside an image of "
			ZEND_LONG_FMT " by " ZEND_LONG_FMT ".", out[0], out[1], out[2], out[3], image->width, image->height);
		return false;
	}
	return true;
}

ZEND_METHOD(DrawRecording, image)
{
	zend_object *image;
	double opacity = 1.0;
	zend_long sampling = 0;
	bool no_sampling = true;
	HashTable *part = NULL;
	zend_long pixels[4] = {0, 0, 0, 0};
	phpdl_recording *r;
	dl_call *call;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 4)
		Z_PARAM_OBJ_OF_CLASS(image, phpdl_ce_DrawImage)
		Z_PARAM_OPTIONAL
		Z_PARAM_DOUBLE(opacity)
		Z_PARAM_LONG_OR_NULL(sampling, no_sampling)
		Z_PARAM_ARRAY_HT_OR_NULL(part)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL
			|| !phpdl_operand_ready(image)
			|| !phpdl_within(opacity, 0.0, 1.0, "opacity")
			|| (!no_sampling && !phpdl_code(sampling, DL_SAMPLING_NEAREST, "sampling"))
			|| (part != NULL && !phpdl_part_of(part, phpdl_image_from(image), pixels))) {
		RETURN_THROWS();
	}
	call = phpdl_add(&r->calls, DL_IMAGE);
	call->value = image;
	GC_ADDREF(image);
	call->placing = emalloc(sizeof(dl_placing));
	call->placing->opacity = opacity;
	call->placing->sampling = no_sampling ? DL_SAMPLING_NONE : (int) sampling;
	call->placing->has_part = part != NULL;
	memcpy(call->placing->part, pixels, sizeof(pixels));
}

ZEND_METHOD(DrawRecording, save)
{
	phpdl_recording *r;

	ZEND_PARSE_PARAMETERS_NONE();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL) {
		RETURN_THROWS();
	}
	phpdl_add(&r->calls, DL_SAVE);
}

ZEND_METHOD(DrawRecording, restore)
{
	phpdl_recording *r;

	ZEND_PARSE_PARAMETERS_NONE();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL) {
		RETURN_THROWS();
	}
	phpdl_add(&r->calls, DL_RESTORE);
}

ZEND_METHOD(DrawRecording, transform)
{
	zend_object *matrix;
	phpdl_recording *r;
	dl_call *call;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ_OF_CLASS(matrix, phpdl_ce_DrawMatrix)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL || !phpdl_operand_ready(matrix)) {
		RETURN_THROWS();
	}
	call = phpdl_add(&r->calls, DL_TRANSFORM);
	call->value = matrix;
	GC_ADDREF(matrix);
}

ZEND_METHOD(DrawRecording, clip)
{
	zend_object *given, *path;
	phpdl_recording *r;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJ_OF_CLASS(given, phpdl_ce_DrawPath)
	ZEND_PARSE_PARAMETERS_END();

	if ((r = phpdl_open(Z_OBJ_P(ZEND_THIS))) == NULL || (path = phpdl_path_kept(given)) == NULL) {
		RETURN_THROWS();
	}
	phpdl_add(&r->calls, DL_CLIP)->value = path;
}

bool phpdl_recording_take(phpdl_recording *r, dl_calls *into)
{
	uint32_t saves = 0;

	if (r->spent) {
		zend_throw_error(NULL, "A DrawRecording is spent once a DrawPicture has taken its calls.");
		return false;
	}
	for (uint32_t i = 0; i < r->calls.n; i++) {
		if (r->calls.v[i].kind == DL_SAVE) {
			saves++;
		} else if (r->calls.v[i].kind == DL_RESTORE) {
			if (saves == 0) {
				phpdl_refuse(DL_UNPAIRED, "restore", 0.0, "A restore() has no save() open before it.");
				return false;
			}
			saves--;
		}
	}
	if (saves > 0) {
		phpdl_refuse(DL_UNPAIRED, "save", 0.0, "%u save() left open.", saves);
		return false;
	}
	r->spent = true;
	*into = r->calls;
	memset(&r->calls, 0, sizeof(r->calls));

	/* The picture never grows: give back the room kept for more calls. */
	if (into->cap > into->n && into->n > 0) {
		into->v = safe_erealloc(into->v, into->n, sizeof(dl_call), 0);
		into->cap = into->n;
	}
	return true;
}

void phpdl_register_DrawRecording(void)
{
	phpdl_ce_DrawRecording = register_class_DrawRecording();
	phpdl_ce_DrawRecording->create_object = phpdl_recording_create;

	memcpy(&phpdl_recording_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_recording_handlers.offset = XtOffsetOf(phpdl_recording, std);
	phpdl_recording_handlers.free_obj = phpdl_recording_free;
	phpdl_recording_handlers.get_gc = phpdl_recording_gc;
	phpdl_recording_handlers.clone_obj = NULL;
}
