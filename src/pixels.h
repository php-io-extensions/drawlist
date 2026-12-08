/*
 * Pixel formats and muxing between them. Plain C over memory at an address; no Zend.
 *
 * A pixel's word is the same whatever the storage order: 0/1 for mono (1 is lit, white), a gray level or an ink's
 * code for index layouts, 0xRGB at 12 bits, RGB565 at 16, 0xRRGGBB with the low two bits of each channel zero at
 * 18, 0xRRGGBB at 24, 0xRRGGBBAA at 32, and a mask of inks for planar (0 is paper).
 *
 * Every step of a conversion is integer arithmetic, in the order .okf/api/muxing.md writes down.
 */
#ifndef DL_PIXELS_H
#define DL_PIXELS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PX_MAX_INKS 16
#define PX_MAX_SIDE 65535
#define PX_NOISE_SIDE 64
#define PX_INK_CELLS 32768

enum {
	PX_LAYOUT_MONO_ROWS = 0,   /* 1 bit a pixel, rows padded to a byte */
	PX_LAYOUT_MONO_PAGES = 1,  /* 1 bit a pixel, one byte a column for each 8-row page */
	PX_LAYOUT_INDEX2 = 2,      /* 2, 4 or 8 bits a pixel, rows padded to a byte */
	PX_LAYOUT_INDEX4 = 3,
	PX_LAYOUT_INDEX8 = 4,
	PX_LAYOUT_RGB444 = 5,      /* two pixels in three bytes */
	PX_LAYOUT_RGB565 = 6,
	PX_LAYOUT_RGB666 = 7,      /* three bytes, six significant bits at the top of each */
	PX_LAYOUT_RGB888 = 8,
	PX_LAYOUT_RGBA8888 = 9,
	PX_LAYOUT_PLANAR = 10      /* one 1-bit plane an ink, each packed as mono rows */
};

enum { PX_BIT_ORDER_MSB = 0, PX_BIT_ORDER_LSB = 1 };
enum { PX_BYTE_ORDER_MSB = 0, PX_BYTE_ORDER_LSB = 1 };
enum { PX_CHANNELS_RGB = 0, PX_CHANNELS_BGR = 1, PX_CHANNELS_RGBA = 2, PX_CHANNELS_BGRA = 3, PX_CHANNELS_ARGB = 4, PX_CHANNELS_ABGR = 5 };
enum { PX_SCAN_TOP_DOWN = 0, PX_SCAN_BOTTOM_UP = 1 };
enum { PX_ALPHA_NONE = 0, PX_ALPHA_STRAIGHT = 1, PX_ALPHA_PREMULTIPLIED = 2 };
enum { PX_DITHER_NONE = 0, PX_DITHER_ORDERED = 1, PX_DITHER_DIFFUSED = 2 };

/* What a format reduces color to. */
enum { PX_MODE_GRAY = 0, PX_MODE_INK = 1, PX_MODE_RGB = 2 };

/* Why a format was refused: a part outside its values, or a palette not laid out as one. */
enum { PX_FINE = 0, PX_BAD_VALUE = 1, PX_BAD_PALETTE = 2 };

typedef struct {
	uint32_t rgb;      /* 0xRRGGBB */
	uint32_t code;     /* the word an index layout stores for this ink */
	uint8_t inverted;  /* a planar plane that stores this ink as 0 */
} px_ink;

/* How one channel of a color layout, or the gray of a gray layout, is reduced to its levels. */
typedef struct {
	int top;              /* the highest level */
	uint16_t linear[256]; /* the linear light of each level */
	uint8_t low[256];     /* for each stored value: the level at or below it */
	uint16_t ordered[256]; /* the level above is taken when the tile's threshold is below this */
	uint8_t nearest[256];  /* for each stored value: the nearest level in stored values, under MUX_DITHER_NONE */
} px_levels;

typedef struct {
	int layout, bit_order, byte_order, channel_order, scan, alpha;
	int ink_count;
	px_ink inks[PX_MAX_INKS];

	/* worked out by px_format_resolve() */
	int mode;
	int bits;              /* bits of an index layout's word */
	bool white;            /* the background alpha lands on */
	px_levels levels[3];   /* red, green, blue of a color layout under 8 bits; [0] the gray of a gray layout */
	int candidates;        /* the inks a color is reduced to: planar paper first, then the palette */
	uint32_t candidate_rgb[PX_MAX_INKS + 1];
	uint32_t candidate_word[PX_MAX_INKS + 1];
	uint8_t *ink_of;       /* PX_INK_CELLS entries, a candidate for each 5-bit color; allocated, or NULL */
} px_format;

typedef struct {
	int x, y, width, height;
} px_rect;

/* The memory a mux reads or writes: where it is, bytes from one row (or page row) to the next, its size. */
typedef struct {
	uint8_t *bytes;
	size_t stride;
	int width, height;
} px_image;

extern const uint16_t px_linear[256];
extern const uint8_t px_noise[PX_NOISE_SIDE * PX_NOISE_SIDE];
extern const uint8_t px_stored_of[65536];

/*
 * Checks a format and works out what it reduces to. PX_FINE when it is usable; otherwise *what names the part,
 * *value is what it was (an ink's place for the palette) and `message`, `room` bytes, says why. The ink table is
 * not built here.
 */
int px_format_resolve(px_format *format, const char **what, long *value, char *message, size_t room);

/* Builds the ink table of a format with a palette. False when it cannot be allocated. */
bool px_format_inks(px_format *format);

void px_format_free(px_format *format);

/* Bytes from one row to the next when the rows are packed: from one page row to the next for mono pages. */
size_t px_row_bytes(const px_format *format, int width);

/* Bytes an image of this stride and height takes: every plane of a planar one. */
size_t px_size(const px_format *format, size_t stride, int width, int height);

/* A rect grown to what the format can address, inside the image. */
px_rect px_grow(const px_format *format, int width, int height, px_rect rect);

/* One pixel as 0xRRGGBBAA, straight. */
uint32_t px_pixel(const px_format *format, const px_image *image, int x, int y);

/* One straight 0xRRGGBBAA color into every pixel of a rect inside the image. */
void px_fill(const px_format *format, const px_image *image, px_rect rect, uint32_t rgba);

/*
 * The pixels of `source` inside `rect` into `target`, an image of the rect's size, with their alpha. Both formats are
 * 32-bit.
 */
void px_convert(const px_format *from, const px_image *source, px_rect rect, const px_format *to, const px_image *target);

/*
 * A gd image's rows of truecolor pixels, each 0xAARRGGBB with 7 bits of alpha where 0 is opaque, into `target`, an image
 * of its size in a 32-bit format.
 */
void px_from_gd(const int *const *rows, const px_format *to, const px_image *target);

/*
 * The pixels of `from` inside each rect into `to`, in its format; both the same size, every rect inside. Each rect is
 * grown first, and the grown rects are left in `written`, `count` of them. Two formats of the same bytes copy each
 * grown rect word for word, under every dither. Otherwise, with PX_DITHER_DIFFUSED and at least one rect, the whole
 * image is muxed, with `carry` (PX_CARRY(width) entries) for the error carried, and `written` holds it once. No rect
 * writes nothing. *written_count says how many were left.
 */
void px_mux(const px_format *from, const px_image *source, const px_format *to, const px_image *target,
	const px_rect *rects, size_t count, int dither, int32_t *carry, px_rect *written, size_t *written_count);

/* The entries of carried error PX_DITHER_DIFFUSED needs for an image this wide: two rows of three channels. */
#define PX_CARRY(width) (((size_t) (width) + 2) * 6)

#endif
