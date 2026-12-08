/*
 * What the class sources share: the Zend objects that hold the store, the class
 * entries and the refusal.
 */
#ifndef PHPDL_RUNTIME_H
#define PHPDL_RUNTIME_H

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "php.h"
#include "zend_exceptions.h"
#include "php_drawlist.h"
#include "boxes.h"
#include "pixels.h"

/* Why something was refused: DrawListException's code. */
enum {
	DL_NO_START = 1,
	DL_NOT_FINITE = 2,
	DL_OUT_OF_RANGE = 3,
	DL_UNPAIRED = 4,
	DL_HELD = 5,
	DL_UNDER_ITSELF = 6,
	DL_BAD_LIST = 7,
	DL_NO_MEMORY = 8
};

enum { DL_FILL_NON_ZERO = 0, DL_FILL_EVEN_ODD = 1 };
enum { DL_CAP_BUTT = 0, DL_CAP_ROUND = 1, DL_CAP_SQUARE = 2 };
enum { DL_JOIN_MITER = 0, DL_JOIN_ROUND = 1, DL_JOIN_BEVEL = 2 };
enum { DL_SPREAD_PAD = 0, DL_SPREAD_REPEAT = 1, DL_SPREAD_REFLECT = 2 };
enum { DL_GRADIENT_LINEAR = 0, DL_GRADIENT_RADIAL = 1 };
enum { DL_SAMPLING_NONE = -1, DL_SAMPLING_SMOOTH = 0, DL_SAMPLING_NEAREST = 1 };

/* What was recorded. */
enum {
	DL_FILL,
	DL_STROKE,
	DL_SAVE,
	DL_RESTORE,
	DL_TRANSFORM,
	DL_CLIP,
	DL_GLYPHS,
	DL_IMAGE
};

/* A short path's kinds and numbers stay in the object itself. */
#define DL_PATH_INLINE_KINDS 8
#define DL_PATH_INLINE_NUMBERS 6

/*
 * The segments of a path as two blocks: one byte for each segment's kind, and the segments' numbers as doubles in
 * the machine's byte order, with the box of their points.
 */
typedef struct {
	uint8_t *kinds;        /* `first_kinds`, or an allocation once they outgrow it */
	double *numbers;       /* `first_numbers`, likewise */
	uint32_t nkinds, nnumbers;
	uint32_t kinds_room, numbers_room;
	bool has_box;
	dl_box box;
	double first_numbers[DL_PATH_INLINE_NUMBERS];
	uint8_t first_kinds[DL_PATH_INLINE_KINDS];
} dl_geometry;

typedef struct {
	dl_geometry geometry;
	double start[2];       /* of the open subpath */
	double current[2];     /* the end of the last segment; after a close, the start it joined */
	bool has_current;
	bool closed;           /* the last segment is a close: the next one first moves to the start */
	bool frozen;           /* a recorded copy: it does not change */
	zend_object *snapshot; /* the copy a recording keeps of the path as it is, counted; gone at the next segment */
	zend_object std;
} phpdl_path;

typedef struct {
	bool constructed;
	double m[6];
	zend_object std;
} phpdl_matrix;

typedef struct {
	bool constructed;
	zend_long cap, join;
	double width, miter_limit, dash_offset, reach;
	double *dashes;
	uint32_t ndashes;
	zend_object std;
} phpdl_stroke;

typedef struct {
	bool constructed;
	double c[4];
	zend_object std;
} phpdl_solid;

typedef struct {
	bool constructed;
	zend_long kind, spread;
	double geometry[4];
	double (*stops)[5];
	uint32_t nstops;
	zend_object std;
} phpdl_gradient;

/* A run of glyphs: the box around its ink, when it has any. */
typedef struct {
	bool constructed;
	bool has_ink;
	dl_box ink;
	zend_object std;
} phpdl_glyph_run;

/* An image: its size in pixels. */
typedef struct {
	bool constructed;
	zend_long width, height;
	zend_object std;
} phpdl_image;

/* How one recorded image is drawn. */
typedef struct {
	double opacity;
	int sampling;          /* DL_SAMPLING_NONE when none was asked for */
	bool has_part;
	zend_long part[4];     /* x, y, width, height, in the image's pixels */
} dl_placing;

/* One recorded call. An operand a call does not take is NULL; each one held is counted. */
typedef struct {
	uint8_t kind;          /* DL_FILL .. DL_IMAGE */
	uint8_t rule;          /* DL_FILL: DL_FILL_NON_ZERO or DL_FILL_EVEN_ODD */
	zend_object *value;    /* the path, the matrix, the glyph run, or the image */
	zend_object *paint;    /* DL_FILL, DL_STROKE and DL_GLYPHS */
	zend_object *style;    /* DL_STROKE */
	dl_placing *placing;   /* DL_IMAGE: allocated */
} dl_call;

typedef struct {
	dl_call *v;
	uint32_t n, cap;
} dl_calls;

typedef struct {
	dl_calls calls;
	bool spent;
	zend_object std;
} phpdl_recording;

typedef struct {
	dl_calls calls;
	bool constructed;
	zend_object *holder;   /* the group that holds it, not counted: the group clears it */
	bool glyphs;           /* a glyphs call was recorded */
	bool images;           /* an image call was recorded */
	bool measured;
	bool has_box;
	dl_box box;
	zend_object std;
} phpdl_picture;

/* One clip above a picture, and the clips above that one. Shared by every picture under it. */
typedef struct _dl_chain {
	uint32_t refcount;
	uint32_t depth;
	struct _dl_chain *above;
	uint8_t *kinds;        /* the clip path's kinds, in the same allocation as its numbers */
	double *numbers;       /* the clip path's numbers, allocated */
	uint32_t nkinds, nnumbers;
	double m[6];
} dl_chain;

/* What the last comparison saw of one picture. */
typedef struct {
	zend_object *picture;  /* counted, so no other picture can take its place */
	double m[6];
	double opacity;
	dl_chain *clips;
	bool has_box;
	dl_box box;
} dl_leaf;

typedef struct {
	dl_leaf *v;
	uint32_t n, cap;
} dl_leaves;

typedef struct {
	zend_object *holder;   /* as phpdl_picture's */
	zend_object **children; /* counted */
	uint32_t n, cap;
	zend_long revision;
	zend_object *matrix;   /* a DrawMatrix, counted, or NULL */
	zend_object *clip;     /* a frozen DrawPath, counted, or NULL */
	double opacity;
	zend_object std;
} phpdl_group;

typedef struct {
	zend_object *root;     /* the group compared, counted */
	dl_leaves seen;
	zend_object std;
} phpdl_comparison;

typedef struct {
	bool constructed;
	px_format format;      /* its ink table is allocated with it */
	zend_object std;
} phpdl_mux_format;

typedef struct {
	bool constructed;
	uint8_t *bytes;        /* calloc()ed: an image too large for the machine is refused, not fatal */
	size_t stride, size;
	zend_object std;
} phpdl_mux_image;

static zend_always_inline phpdl_path *phpdl_path_from(zend_object *object)
{
	return (phpdl_path *) ((char *) object - XtOffsetOf(phpdl_path, std));
}

static zend_always_inline phpdl_matrix *phpdl_matrix_from(zend_object *object)
{
	return (phpdl_matrix *) ((char *) object - XtOffsetOf(phpdl_matrix, std));
}

static zend_always_inline phpdl_stroke *phpdl_stroke_from(zend_object *object)
{
	return (phpdl_stroke *) ((char *) object - XtOffsetOf(phpdl_stroke, std));
}

static zend_always_inline phpdl_solid *phpdl_solid_from(zend_object *object)
{
	return (phpdl_solid *) ((char *) object - XtOffsetOf(phpdl_solid, std));
}

static zend_always_inline phpdl_gradient *phpdl_gradient_from(zend_object *object)
{
	return (phpdl_gradient *) ((char *) object - XtOffsetOf(phpdl_gradient, std));
}

static zend_always_inline phpdl_glyph_run *phpdl_glyph_run_from(zend_object *object)
{
	return (phpdl_glyph_run *) ((char *) object - XtOffsetOf(phpdl_glyph_run, std));
}

static zend_always_inline phpdl_image *phpdl_image_from(zend_object *object)
{
	return (phpdl_image *) ((char *) object - XtOffsetOf(phpdl_image, std));
}

static zend_always_inline phpdl_recording *phpdl_recording_from(zend_object *object)
{
	return (phpdl_recording *) ((char *) object - XtOffsetOf(phpdl_recording, std));
}

static zend_always_inline phpdl_picture *phpdl_picture_from(zend_object *object)
{
	return (phpdl_picture *) ((char *) object - XtOffsetOf(phpdl_picture, std));
}

static zend_always_inline phpdl_group *phpdl_group_from(zend_object *object)
{
	return (phpdl_group *) ((char *) object - XtOffsetOf(phpdl_group, std));
}

static zend_always_inline phpdl_comparison *phpdl_comparison_from(zend_object *object)
{
	return (phpdl_comparison *) ((char *) object - XtOffsetOf(phpdl_comparison, std));
}

static zend_always_inline phpdl_mux_format *phpdl_mux_format_from(zend_object *object)
{
	return (phpdl_mux_format *) ((char *) object - XtOffsetOf(phpdl_mux_format, std));
}

static zend_always_inline phpdl_mux_image *phpdl_mux_image_from(zend_object *object)
{
	return (phpdl_mux_image *) ((char *) object - XtOffsetOf(phpdl_mux_image, std));
}

extern zend_class_entry *phpdl_ce_DrawListException;
extern zend_class_entry *phpdl_ce_DrawPath;
extern zend_class_entry *phpdl_ce_DrawMatrix;
extern zend_class_entry *phpdl_ce_DrawStrokeStyle;
extern zend_class_entry *phpdl_ce_DrawSolidPaint;
extern zend_class_entry *phpdl_ce_DrawGradientPaint;
extern zend_class_entry *phpdl_ce_DrawGlyphRun;
extern zend_class_entry *phpdl_ce_DrawImage;
extern zend_class_entry *phpdl_ce_DrawRecording;
extern zend_class_entry *phpdl_ce_DrawPicture;
extern zend_class_entry *phpdl_ce_DrawGroup;
extern zend_class_entry *phpdl_ce_DrawComparison;
extern zend_class_entry *phpdl_ce_MuxFormat;
extern zend_class_entry *phpdl_ce_MuxImage;

void phpdl_register_DrawPath(void);
void phpdl_register_DrawMatrix(void);
void phpdl_register_DrawStrokeStyle(void);
void phpdl_register_DrawSolidPaint(void);
void phpdl_register_DrawGradientPaint(void);
void phpdl_register_DrawGlyphRun(void);
void phpdl_register_DrawImage(void);
void phpdl_register_DrawRecording(void);
void phpdl_register_DrawPicture(void);
void phpdl_register_DrawGroup(void);
void phpdl_register_DrawComparison(void);
void phpdl_register_MuxFormat(void);
void phpdl_register_MuxImage(void);

/* The format of a MuxFormat, or NULL with the Error thrown when its constructor never ran. */
const px_format *phpdl_mux_format_of(zend_object *object);

/* True for a format of 32 bits a pixel; otherwise refused under the name what. */
bool phpdl_32_bit(const px_format *format, const char *what);

#ifdef DRAWLIST_GD
/* Finds what mux_gd() needs of PHP's gd. False when gd is not loaded. */
bool phpdl_gd_start(void);
#endif

/* Gives a MuxImage its zeroed memory. False, with the refusal, when the machine has not got it. */
bool phpdl_mux_image_allocate(phpdl_mux_image *image, const px_format *format, int width, int height);

/* Throws a DrawListException with its code, $what, $value and the message. */
void phpdl_refuse(zend_long code, const char *what, double value, const char *format, ...) ZEND_ATTRIBUTE_FORMAT(printf, 4, 5);

/* True when number is finite; otherwise refused as DRAW_LIST_NOT_FINITE under the name what. */
bool phpdl_finite(double number, const char *what);

/* True when number is finite and in low..high; otherwise refused, as not finite or out of range. */
bool phpdl_within(double number, double low, double high, const char *what);

/* True when code is 0..last; otherwise refused as DRAW_LIST_OUT_OF_RANGE under the name what. */
bool phpdl_code(zend_long code, zend_long last, const char *what);

/*
 * The numbers of a list of exactly n, in order, into out. False, with the refusal thrown, when it
 * is no such list (DRAW_LIST_BAD_LIST at `place`) or a number is not finite.
 */
bool phpdl_numbers_of(zval *list, double *out, uint32_t n, uint32_t place, const char *what);

/* The Error for a second construction. True when *constructed was false, which it then sets. */
bool phpdl_construct_once(bool *constructed, const char *class_name);

/* The Error for using an operand that was never constructed; true when it was. */
bool phpdl_operand_ready(zend_object *operand);

/* The values a userland subclass declares, then its dynamic ones: what a get_gc of ours returns beside its buffer. */
static zend_always_inline HashTable *phpdl_properties_gc(zend_object *object, zend_get_gc_buffer *buffer)
{
	if (object->properties != NULL) {
		return object->properties;
	}
	for (int i = 0; i < object->ce->default_properties_count; i++) {
		zend_get_gc_buffer_add_zval(buffer, &object->properties_table[i]);
	}
	return NULL;
}

/*
 * The copy of `path` a recording or a group keeps, which never changes, with a reference for the
 * caller: the path itself when it is such a copy. NULL, with an exception, when none can be made.
 */
zend_object *phpdl_path_kept(zend_object *path);

/* Whether two paths' segments are the same: the same counts and the same bytes in both blocks. */
bool phpdl_segments_equal(const uint8_t *akinds, uint32_t ankinds, const double *anumbers, uint32_t annumbers,
	const uint8_t *bkinds, uint32_t bnkinds, const double *bnumbers, uint32_t bnnumbers);

void phpdl_calls_free(dl_calls *calls);
void phpdl_calls_gc(zend_get_gc_buffer *buffer, const dl_calls *calls);

/*
 * Gives a recording's calls to a picture and spends the recording. False, with the Error or the
 * refusal thrown, when it is spent or its save() and restore() calls do not pair.
 */
bool phpdl_recording_take(phpdl_recording *recording, dl_calls *into);

/* Works out the picture's box once. False, with the refusal thrown, when a product of its matrices is not finite. */
bool phpdl_picture_measure(phpdl_picture *picture);

/* A box as the PHP list [x0, y0, x1, y1], or null. */
void phpdl_return_box(zval *return_value, bool has, dl_box box);

/* A list of n numbers. */
void phpdl_return_numbers(zval *return_value, const double *numbers, uint32_t n);

#endif
