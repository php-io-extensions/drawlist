/*
 * DrawPicture: the calls of one recording. It plays them back and works out
 * the box of what they draw.
 */

#include "runtime.h"
#include "../stubs/DrawPicture_arginfo.h"

zend_class_entry *phpdl_ce_DrawPicture;
static zend_object_handlers phpdl_picture_handlers;

/* The method replay() calls for each kind of call, interned once in MINIT. */
static zend_string *phpdl_method[DL_IMAGE + 1];

static zend_object *phpdl_picture_create(zend_class_entry *ce)
{
	phpdl_picture *p = zend_object_alloc(sizeof(phpdl_picture), ce);

	memset(&p->calls, 0, sizeof(p->calls));
	p->constructed = false;
	p->holder = NULL;
	p->glyphs = false;
	p->images = false;
	p->measured = false;
	p->has_box = false;
	zend_object_std_init(&p->std, ce);
	object_properties_init(&p->std, ce);
	p->std.handlers = &phpdl_picture_handlers;
	return &p->std;
}

static void phpdl_picture_free(zend_object *object)
{
	phpdl_calls_free(&phpdl_picture_from(object)->calls);
	zend_object_std_dtor(object);
}

static HashTable *phpdl_picture_gc(zend_object *object, zval **table, int *count)
{
	zend_get_gc_buffer *buffer = zend_get_gc_buffer_create();

	phpdl_calls_gc(buffer, &phpdl_picture_from(object)->calls);
	zend_get_gc_buffer_use(buffer, table, count);
	return zend_std_get_properties(object);
}

bool phpdl_picture_measure(phpdl_picture *picture)
{
	const dl_calls *calls = &picture->calls;
	double m[6], product[6], bad = 0.0;
	double (*saved)[6] = NULL;
	uint32_t depth = 0, room = 0;
	dl_box box = {0.0, 0.0, 0.0, 0.0};
	bool has = false;

	if (picture->measured) {
		return true;
	}
	dl_matrix_identity(m);
	for (uint32_t i = 0; i < calls->n; i++) {
		const dl_call *call = &calls->v[i];

		switch (call->kind) {
			case DL_SAVE:
				if (depth == room) {
					room = room == 0 ? 4 : room * 2;
					saved = safe_erealloc(saved, room, sizeof(*saved), 0);
				}
				memcpy(saved[depth++], m, sizeof(m));
				break;
			case DL_RESTORE:
				/* The constructor let no restore() through without its save(). */
				memcpy(m, saved[--depth], sizeof(m));
				break;
			case DL_TRANSFORM:
				if (!dl_matrix_multiply(m, phpdl_matrix_from(call->value)->m, product, &bad)) {
					if (saved != NULL) {
						efree(saved);
					}
					phpdl_refuse(DL_NOT_FINITE, "matrix", bad, "A product of the picture's matrices is not finite, got %g.", bad);
					return false;
				}
				memcpy(m, product, sizeof(m));
				break;
			case DL_FILL:
			case DL_STROKE: {
				const dl_geometry *path = &phpdl_path_from(call->value)->geometry;
				dl_box drawn;

				if (!path->has_box) {
					break;
				}
				drawn = call->kind == DL_STROKE ? dl_box_grown(path->box, phpdl_stroke_from(call->style)->reach) : path->box;
				dl_box_join(&box, &has, dl_box_through(drawn, m));
				break;
			}
			case DL_GLYPHS: {
				const phpdl_glyph_run *run = phpdl_glyph_run_from(call->value);

				if (run->has_ink) {
					dl_box_join(&box, &has, dl_box_through(run->ink, m));
				}
				break;
			}
			case DL_IMAGE: {
				const phpdl_image *image = phpdl_image_from(call->value);
				const dl_placing *placing = call->placing;
				const dl_box drawn = {0.0, 0.0,
					(double) (placing->has_part ? placing->part[2] : image->width),
					(double) (placing->has_part ? placing->part[3] : image->height)};

				dl_box_join(&box, &has, dl_box_through(drawn, m));
				break;
			}
			default:
				break;
		}
	}
	if (saved != NULL) {
		efree(saved);
	}
	picture->box = box;
	picture->has_box = has;
	picture->measured = true;
	return true;
}

ZEND_METHOD(DrawPicture, __construct)
{
	zval *given;
	phpdl_picture *p;
	phpdl_recording *r;

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 1)
		Z_PARAM_OBJECT_OF_CLASS(given, phpdl_ce_DrawRecording)
	ZEND_PARSE_PARAMETERS_END();

	p = phpdl_picture_from(Z_OBJ_P(ZEND_THIS));
	if (p->constructed) {
		zend_throw_error(NULL, "A DrawPicture is constructed once.");
		RETURN_THROWS();
	}
	r = phpdl_recording_from(Z_OBJ_P(given));
	if (!phpdl_recording_take(r, &p->calls)) {
		RETURN_THROWS();
	}
	for (uint32_t i = 0; i < p->calls.n; i++) {
		if (p->calls.v[i].kind == DL_GLYPHS) {
			p->glyphs = true;
		} else if (p->calls.v[i].kind == DL_IMAGE) {
			p->images = true;
		}
	}
	p->constructed = true;
}

/* The method `reader` has for a kind of call; NULL, with an Error thrown, when it has none it may call. */
static zend_function *phpdl_method_of(zend_object *reader, zend_string *method)
{
	zend_object *object = reader;
	zend_function *function = object->handlers->get_method(&object, method, NULL);

	if (function == NULL && !EG(exception)) {
		zend_throw_error(NULL, "Call to undefined method %s::%s()", ZSTR_VAL(reader->ce->name), ZSTR_VAL(method));
	}
	return function;
}

/* The part an image is drawn from, as the list [x, y, width, height]; null when it is the whole image. */
static void phpdl_part(zval *part, const dl_placing *placing)
{
	if (!placing->has_part) {
		ZVAL_NULL(part);
		return;
	}
	array_init_size(part, 4);
	for (int i = 0; i < 4; i++) {
		add_next_index_long(part, placing->part[i]);
	}
}

ZEND_METHOD(DrawPicture, replay)
{
	zend_object *reader;
	zval *non_zero = NULL, *even_odd = NULL, *smooth = NULL, *nearest = NULL, rules[2], samplings[2];
	bool glyphs = true, images = true;
	const dl_calls *calls;
	/* Each method is looked up the first time its kind comes. */
	zend_function *found[DL_IMAGE + 1] = {NULL};

	(void) return_value;

	ZEND_PARSE_PARAMETERS_START(1, 7)
		Z_PARAM_OBJ(reader)
		Z_PARAM_OPTIONAL
		Z_PARAM_ZVAL(non_zero)
		Z_PARAM_ZVAL(even_odd)
		Z_PARAM_BOOL(glyphs)
		Z_PARAM_BOOL(images)
		Z_PARAM_ZVAL(smooth)
		Z_PARAM_ZVAL(nearest)
	ZEND_PARSE_PARAMETERS_END();

	/* The four values belong to the caller: this frame holds them while it runs, and nothing after. */
	if (non_zero != NULL) {
		ZVAL_COPY_VALUE(&rules[DL_FILL_NON_ZERO], non_zero);
	} else {
		ZVAL_LONG(&rules[DL_FILL_NON_ZERO], DL_FILL_NON_ZERO);
	}
	if (even_odd != NULL) {
		ZVAL_COPY_VALUE(&rules[DL_FILL_EVEN_ODD], even_odd);
	} else {
		ZVAL_LONG(&rules[DL_FILL_EVEN_ODD], DL_FILL_EVEN_ODD);
	}
	if (smooth != NULL) {
		ZVAL_COPY_VALUE(&samplings[DL_SAMPLING_SMOOTH], smooth);
	} else {
		ZVAL_LONG(&samplings[DL_SAMPLING_SMOOTH], DL_SAMPLING_SMOOTH);
	}
	if (nearest != NULL) {
		ZVAL_COPY_VALUE(&samplings[DL_SAMPLING_NEAREST], nearest);
	} else {
		ZVAL_LONG(&samplings[DL_SAMPLING_NEAREST], DL_SAMPLING_NEAREST);
	}

	calls = &phpdl_picture_from(Z_OBJ_P(ZEND_THIS))->calls;
	for (uint32_t i = 0; i < calls->n; i++) {
		const dl_call *call = &calls->v[i];
		zend_function *function = found[call->kind];
		zval params[4];
		uint32_t n = 0;

		if ((call->kind == DL_GLYPHS && !glyphs) || (call->kind == DL_IMAGE && !images)) {
			continue;
		}
		if (function == NULL) {
			function = phpdl_method_of(reader, phpdl_method[call->kind]);
			if (function == NULL) {
				RETURN_THROWS();
			}
			/* A __call trampoline serves one call and is gone. */
			if (!(function->common.fn_flags & ZEND_ACC_CALL_VIA_TRAMPOLINE)) {
				found[call->kind] = function;
			}
		}
		/* The picture never changes and this call holds it, so its operands need no reference of their own here. */
		switch (call->kind) {
			case DL_FILL:
				ZVAL_OBJ(&params[0], call->value);
				ZVAL_OBJ(&params[1], call->paint);
				ZVAL_COPY_VALUE(&params[2], &rules[call->rule]);
				n = 3;
				break;
			case DL_STROKE:
				ZVAL_OBJ(&params[0], call->value);
				ZVAL_OBJ(&params[1], call->paint);
				ZVAL_OBJ(&params[2], call->style);
				n = 3;
				break;
			case DL_GLYPHS:
				ZVAL_OBJ(&params[0], call->value);
				ZVAL_OBJ(&params[1], call->paint);
				n = 2;
				break;
			case DL_IMAGE:
				ZVAL_OBJ(&params[0], call->value);
				ZVAL_DOUBLE(&params[1], call->placing->opacity);
				if (call->placing->sampling == DL_SAMPLING_NONE) {
					ZVAL_NULL(&params[2]);
				} else {
					ZVAL_COPY_VALUE(&params[2], &samplings[call->placing->sampling]);
				}
				phpdl_part(&params[3], call->placing);
				n = 4;
				break;
			case DL_TRANSFORM:
			case DL_CLIP:
				ZVAL_OBJ(&params[0], call->value);
				n = 1;
				break;
			default:
				break;
		}
		zend_call_known_function(function, reader, reader->ce, NULL, n, params, NULL);
		if (call->kind == DL_IMAGE) {
			zval_ptr_dtor(&params[3]);
		}
		if (EG(exception)) {
			RETURN_THROWS();
		}
	}
}

ZEND_METHOD(DrawPicture, box)
{
	phpdl_picture *p;

	ZEND_PARSE_PARAMETERS_NONE();

	p = phpdl_picture_from(Z_OBJ_P(ZEND_THIS));
	if (!phpdl_picture_measure(p)) {
		RETURN_THROWS();
	}
	phpdl_return_box(return_value, p->has_box, p->box);
}

ZEND_METHOD(DrawPicture, holdsGlyphs)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_BOOL(phpdl_picture_from(Z_OBJ_P(ZEND_THIS))->glyphs);
}

ZEND_METHOD(DrawPicture, holdsImages)
{
	ZEND_PARSE_PARAMETERS_NONE();

	RETURN_BOOL(phpdl_picture_from(Z_OBJ_P(ZEND_THIS))->images);
}

ZEND_METHOD(DrawPicture, holder)
{
	zend_object *holder;

	ZEND_PARSE_PARAMETERS_NONE();

	holder = phpdl_picture_from(Z_OBJ_P(ZEND_THIS))->holder;
	if (holder == NULL) {
		RETURN_NULL();
	}
	RETURN_OBJ_COPY(holder);
}

void phpdl_register_DrawPicture(void)
{
	static const char *const names[DL_IMAGE + 1] = {"fill", "stroke", "save", "restore", "transform", "clip", "glyphs", "image"};

	phpdl_ce_DrawPicture = register_class_DrawPicture();
	phpdl_ce_DrawPicture->create_object = phpdl_picture_create;

	memcpy(&phpdl_picture_handlers, zend_get_std_object_handlers(), sizeof(zend_object_handlers));
	phpdl_picture_handlers.offset = XtOffsetOf(phpdl_picture, std);
	phpdl_picture_handlers.free_obj = phpdl_picture_free;
	phpdl_picture_handlers.get_gc = phpdl_picture_gc;
	phpdl_picture_handlers.clone_obj = NULL;

	for (int i = 0; i <= DL_IMAGE; i++) {
		phpdl_method[i] = zend_string_init_interned(names[i], strlen(names[i]), true);
	}
}
