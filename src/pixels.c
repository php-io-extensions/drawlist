#include "pixels.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Byte offsets of red, green, blue and alpha within a 32-bit pixel, by channel order. */
static const uint8_t px_rgba_at[6][4] = {
	{0, 1, 2, 3}, {0, 1, 2, 3},
	{0, 1, 2, 3},  /* RGBA */
	{2, 1, 0, 3},  /* BGRA */
	{1, 2, 3, 0},  /* ARGB */
	{3, 2, 1, 0},  /* ABGR */
};

/*
 * Oklab's two matrices (Ottosson), each coefficient times 65536, rounded to nearest, with two moved by one so every
 * row of the first sums to 65536 and every row of the second but its first to 0: a gray then has a = b = 0 exactly.
 */
static const int64_t px_lms_of[3][3] = {{27015, 35149, 3372}, {13887, 44611, 7038}, {5787, 18463, 41286}};
static const int64_t px_lab_of[3][3] = {{13792, 52011, -267}, {129630, -159160, 29530}, {1698, 51300, -52998}};

/* The level under NONE for each stored value, top 0: no level has a threshold under NONE. */
static const uint16_t px_no_cut[256] = {0};

static int64_t px_floor_div(int64_t n, int64_t d)
{
	int64_t q = n / d;

	return (n % d != 0 && (n < 0) != (d < 0)) ? q - 1 : q;
}

/* floor(cbrt(n)) for n below 2^51. */
static int64_t px_cbrt(uint64_t n)
{
	uint64_t low = 0, high = (uint64_t) 1 << 17;

	while (low < high) {
		uint64_t mid = (low + high + 1) / 2;

		if (mid * mid * mid <= n) {
			low = mid;
		} else {
			high = mid - 1;
		}
	}
	return (int64_t) low;
}

static void px_oklab(uint32_t rgb, int64_t lab[3])
{
	int64_t linear[3] = {px_linear[(rgb >> 16) & 0xFF], px_linear[(rgb >> 8) & 0xFF], px_linear[rgb & 0xFF]};
	int64_t root[3];

	for (int i = 0; i < 3; i++) {
		int64_t lms = px_floor_div(px_lms_of[i][0] * linear[0] + px_lms_of[i][1] * linear[1] + px_lms_of[i][2] * linear[2], 65536);

		root[i] = px_cbrt((uint64_t) lms << 32);
	}
	for (int i = 0; i < 3; i++) {
		lab[i] = px_floor_div(px_lab_of[i][0] * root[0] + px_lab_of[i][1] * root[1] + px_lab_of[i][2] * root[2], 65536);
	}
}

/* round(k / top * 255) in integers. */
static uint32_t px_widen(uint32_t k, uint32_t top)
{
	return (k * 510u + top) / (top * 2u);
}

static void px_levels_build(px_levels *levels, int top)
{
	int k = 0;

	levels->top = top;
	for (int i = 0; i <= top; i++) {
		levels->linear[i] = px_linear[px_widen((uint32_t) i, (uint32_t) top)];
	}
	for (int v = 0; v < 256; v++) {
		while (k < top && px_widen((uint32_t) k + 1, (uint32_t) top) <= (uint32_t) v) {
			k++;
		}
		levels->low[v] = (uint8_t) k;
		levels->ordered[v] = 0;
		levels->nearest[v] = (uint8_t) (((uint32_t) v * (uint32_t) top + 127) / 255);
		if (k < top) {
			int64_t past = (int64_t) px_linear[v] - levels->linear[k];
			int64_t gap = (int64_t) levels->linear[k + 1] - levels->linear[k];

			for (int64_t t = 0; t < 256 && past * 512 >= (2 * t + 1) * gap; t++) {
				levels->ordered[v]++;
			}
		}
	}
}

static bool px_layout_has_bits(int layout)
{
	return layout == PX_LAYOUT_MONO_ROWS || layout == PX_LAYOUT_MONO_PAGES || layout == PX_LAYOUT_INDEX2
		|| layout == PX_LAYOUT_INDEX4 || layout == PX_LAYOUT_PLANAR;
}

#define PX_REFUSE(kind, part, number, ...) do { *what = (part); *value = (long) (number); snprintf(message, room, __VA_ARGS__); return (kind); } while (0)

int px_format_resolve(px_format *f, const char **what, long *value, char *message, size_t room)
{
	bool color = f->layout >= PX_LAYOUT_RGB444 && f->layout <= PX_LAYOUT_RGB888;
	bool index = f->layout >= PX_LAYOUT_INDEX2 && f->layout <= PX_LAYOUT_INDEX8;

	if (f->layout < PX_LAYOUT_MONO_ROWS || f->layout > PX_LAYOUT_PLANAR) {
		PX_REFUSE(PX_BAD_VALUE, "layout", f->layout, "layout is none of the MUX_LAYOUT_* constants, got %d.", f->layout);
	}
	if (f->bit_order != PX_BIT_ORDER_MSB && f->bit_order != PX_BIT_ORDER_LSB) {
		PX_REFUSE(PX_BAD_VALUE, "bitOrder", f->bit_order, "bitOrder is none of the MUX_BIT_ORDER_* constants, got %d.", f->bit_order);
	}
	if (f->bit_order == PX_BIT_ORDER_LSB && !px_layout_has_bits(f->layout)) {
		PX_REFUSE(PX_BAD_VALUE, "bitOrder", f->bit_order, "bitOrder is MUX_BIT_ORDER_MSB for a layout that packs no pixel into part of a byte, got %d.", f->bit_order);
	}
	if (f->byte_order != PX_BYTE_ORDER_MSB && f->byte_order != PX_BYTE_ORDER_LSB) {
		PX_REFUSE(PX_BAD_VALUE, "byteOrder", f->byte_order, "byteOrder is none of the MUX_BYTE_ORDER_* constants, got %d.", f->byte_order);
	}
	if (f->byte_order == PX_BYTE_ORDER_LSB && f->layout != PX_LAYOUT_RGB565) {
		PX_REFUSE(PX_BAD_VALUE, "byteOrder", f->byte_order, "byteOrder is MUX_BYTE_ORDER_MSB for every layout but MUX_LAYOUT_RGB565, got %d.", f->byte_order);
	}
	if (f->layout == PX_LAYOUT_RGBA8888) {
		if (f->channel_order < PX_CHANNELS_RGBA || f->channel_order > PX_CHANNELS_ABGR) {
			PX_REFUSE(PX_BAD_VALUE, "channelOrder", f->channel_order, "channelOrder of a 32-bit layout is MUX_CHANNELS_RGBA, _BGRA, _ARGB or _ABGR, got %d.", f->channel_order);
		}
	} else if (color) {
		if (f->channel_order != PX_CHANNELS_RGB && f->channel_order != PX_CHANNELS_BGR) {
			PX_REFUSE(PX_BAD_VALUE, "channelOrder", f->channel_order, "channelOrder of a 12 to 24-bit layout is MUX_CHANNELS_RGB or MUX_CHANNELS_BGR, got %d.", f->channel_order);
		}
	} else if (f->channel_order != PX_CHANNELS_RGB) {
		PX_REFUSE(PX_BAD_VALUE, "channelOrder", f->channel_order, "channelOrder is MUX_CHANNELS_RGB for a layout with no channels, got %d.", f->channel_order);
	}
	if (f->scan != PX_SCAN_TOP_DOWN && f->scan != PX_SCAN_BOTTOM_UP) {
		PX_REFUSE(PX_BAD_VALUE, "scan", f->scan, "scan is none of the MUX_SCAN_* constants, got %d.", f->scan);
	}
	if (f->layout == PX_LAYOUT_RGBA8888) {
		if (f->alpha != PX_ALPHA_STRAIGHT && f->alpha != PX_ALPHA_PREMULTIPLIED) {
			PX_REFUSE(PX_BAD_VALUE, "alpha", f->alpha, "alpha of a 32-bit layout is MUX_ALPHA_STRAIGHT or MUX_ALPHA_PREMULTIPLIED, got %d.", f->alpha);
		}
	} else if (f->alpha != PX_ALPHA_NONE) {
		PX_REFUSE(PX_BAD_VALUE, "alpha", f->alpha, "alpha is MUX_ALPHA_NONE for a layout with no alpha, got %d.", f->alpha);
	}

	f->bits = f->layout == PX_LAYOUT_INDEX2 ? 2 : f->layout == PX_LAYOUT_INDEX4 ? 4 : f->layout == PX_LAYOUT_INDEX8 ? 8 : 0;
	if (f->ink_count > 0 && !index && f->layout != PX_LAYOUT_PLANAR) {
		PX_REFUSE(PX_BAD_PALETTE, "palette", 0, "palette is empty for a layout with no inks, got %d inks.", f->ink_count);
	}
	if (f->layout == PX_LAYOUT_PLANAR && f->ink_count < 1) {
		PX_REFUSE(PX_BAD_PALETTE, "palette", 0, "palette of a planar layout holds an ink, got none.");
	}
	if (index && f->ink_count > (1 << f->bits)) {
		PX_REFUSE(PX_BAD_PALETTE, "palette", f->ink_count, "palette holds at most %d inks at %d bits, got %d.", 1 << f->bits, f->bits, f->ink_count);
	}
	for (int k = 0; k < f->ink_count; k++) {
		if (f->inks[k].rgb > 0xFFFFFF) {
			PX_REFUSE(PX_BAD_PALETTE, "palette", k, "palette has an ink's color as 0xRRGGBB, got 0x%X at %d.", f->inks[k].rgb, k);
		}
		if (index && f->inks[k].code > (uint32_t) (1 << f->bits) - 1) {
			PX_REFUSE(PX_BAD_PALETTE, "palette", k, "palette has an ink's code below %d at %d bits, got %u at %d.", 1 << f->bits, f->bits, f->inks[k].code, k);
		}
		if (index && f->inks[k].inverted) {
			PX_REFUSE(PX_BAD_PALETTE, "palette", k, "palette inverts an ink only in a planar layout, got an inverted ink at %d.", k);
		}
		if (f->layout == PX_LAYOUT_PLANAR && f->inks[k].code != 0) {
			PX_REFUSE(PX_BAD_PALETTE, "palette", k, "palette gives an ink of a planar layout the code 0, got %u at %d.", f->inks[k].code, k);
		}
		for (int j = 0; index && j < k; j++) {
			if (f->inks[j].code == f->inks[k].code) {
				PX_REFUSE(PX_BAD_PALETTE, "palette", k, "palette gives each ink its own code, got the code %u again at %d.", f->inks[k].code, k);
			}
		}
	}

	f->candidates = 0;
	f->white = false;
	f->ink_of = NULL;
	if (f->layout == PX_LAYOUT_PLANAR) {
		f->candidate_rgb[0] = 0xFFFFFF;
		f->candidate_word[0] = 0;
		f->candidates = 1;
		f->white = true;
	}
	for (int k = 0; k < f->ink_count; k++) {
		f->candidate_rgb[f->candidates] = f->inks[k].rgb;
		f->candidate_word[f->candidates] = f->layout == PX_LAYOUT_PLANAR ? 1u << k : f->inks[k].code;
		f->candidates++;
		if (f->inks[k].rgb == 0xFFFFFF) {
			f->white = true;
		}
	}

	if (f->candidates > 0) {
		f->mode = PX_MODE_INK;
	} else if (f->layout <= PX_LAYOUT_INDEX8) {
		f->mode = PX_MODE_GRAY;
		px_levels_build(&f->levels[0], f->bits == 0 ? 1 : (1 << f->bits) - 1);
	} else {
		f->mode = PX_MODE_RGB;
		if (f->layout == PX_LAYOUT_RGB444) {
			for (int c = 0; c < 3; c++) {
				px_levels_build(&f->levels[c], 15);
			}
		} else if (f->layout == PX_LAYOUT_RGB565) {
			px_levels_build(&f->levels[0], 31);
			px_levels_build(&f->levels[1], 63);
			px_levels_build(&f->levels[2], 31);
		} else if (f->layout == PX_LAYOUT_RGB666) {
			for (int c = 0; c < 3; c++) {
				px_levels_build(&f->levels[c], 63);
			}
		}
	}
	return PX_FINE;
}

bool px_format_inks(px_format *f)
{
	int64_t lab[PX_MAX_INKS + 1][3];

	if (f->candidates == 0) {
		return true;
	}
	f->ink_of = malloc(PX_INK_CELLS);
	if (f->ink_of == NULL) {
		return false;
	}
	for (int k = 0; k < f->candidates; k++) {
		px_oklab(f->candidate_rgb[k], lab[k]);
	}
	for (uint32_t cell = 0; cell < PX_INK_CELLS; cell++) {
		uint32_t r = cell >> 10, g = (cell >> 5) & 31, b = cell & 31;
		uint32_t rgb = (((r << 3) | (r >> 2)) << 16) | (((g << 3) | (g >> 2)) << 8) | ((b << 3) | (b >> 2));
		int64_t at[3], best_distance = 0;
		int best = 0;

		px_oklab(rgb, at);
		for (int k = 0; k < f->candidates; k++) {
			int64_t d0 = at[0] - lab[k][0], d1 = at[1] - lab[k][1], d2 = at[2] - lab[k][2];
			int64_t distance = d0 * d0 + d1 * d1 + d2 * d2;

			if (k == 0 || distance < best_distance) {
				best = k;
				best_distance = distance;
			}
		}
		f->ink_of[cell] = (uint8_t) best;
	}
	return true;
}

void px_format_free(px_format *f)
{
	free(f->ink_of);
	f->ink_of = NULL;
}

size_t px_row_bytes(const px_format *f, int width)
{
	switch (f->layout) {
		case PX_LAYOUT_MONO_ROWS:
		case PX_LAYOUT_PLANAR:
			return ((size_t) width + 7) / 8;
		case PX_LAYOUT_MONO_PAGES:
			return (size_t) width;
		case PX_LAYOUT_INDEX2:
		case PX_LAYOUT_INDEX4:
		case PX_LAYOUT_INDEX8:
			return ((size_t) width * (size_t) f->bits + 7) / 8;
		case PX_LAYOUT_RGB444:
			return (((size_t) width + 1) / 2) * 3;
		case PX_LAYOUT_RGB565:
			return (size_t) width * 2;
		case PX_LAYOUT_RGB666:
		case PX_LAYOUT_RGB888:
			return (size_t) width * 3;
		default:
			return (size_t) width * 4;
	}
}

size_t px_size(const px_format *f, size_t stride, int width, int height)
{
	(void) width;

	if (f->layout == PX_LAYOUT_MONO_PAGES) {
		return stride * (((size_t) height + 7) / 8);
	}
	if (f->layout == PX_LAYOUT_PLANAR) {
		return stride * (size_t) height * (size_t) f->ink_count;
	}
	return stride * (size_t) height;
}

static int px_round_down(int n, int unit)
{
	return n - n % unit;
}

static int px_round_up(int n, int unit, int limit)
{
	int up = n % unit == 0 ? n : n + unit - n % unit;

	return up < limit ? up : limit;
}

px_rect px_grow(const px_format *f, int width, int height, px_rect r)
{
	int columns = 1;

	if (f->layout == PX_LAYOUT_MONO_PAGES) {
		/* Whole pages of the stored rows, which run from the bottom up in a bottom-up scan. */
		int first = f->scan == PX_SCAN_BOTTOM_UP ? height - (r.y + r.height) : r.y;
		int last = first + r.height;

		first = px_round_down(first, 8);
		last = px_round_up(last, 8, height);
		r.y = f->scan == PX_SCAN_BOTTOM_UP ? height - last : first;
		r.height = last - first;
		return r;
	}
	switch (f->layout) {
		case PX_LAYOUT_MONO_ROWS:
		case PX_LAYOUT_PLANAR:
			columns = 8;
			break;
		case PX_LAYOUT_INDEX2:
			columns = 4;
			break;
		case PX_LAYOUT_INDEX4:
		case PX_LAYOUT_RGB444:
			columns = 2;
			break;
		default:
			return r;
	}
	{
		int last = px_round_up(r.x + r.width, columns, width);

		r.x = px_round_down(r.x, columns);
		r.width = last - r.x;
	}
	return r;
}

static uint32_t px_swap444(uint32_t word)
{
	return ((word & 0xF) << 8) | (word & 0xF0) | (word >> 8);
}

static uint32_t px_swap565(uint32_t word)
{
	return ((word & 0x1F) << 11) | (word & 0x07E0) | (word >> 11);
}

static void px_put_bit(uint8_t *byte, int bit, uint32_t on)
{
	*byte = on ? (uint8_t) (*byte | (1u << bit)) : (uint8_t) (*byte & ~(1u << bit));
}

static inline int px_row(const px_format *f, const px_image *image, int y)
{
	return f->scan == PX_SCAN_BOTTOM_UP ? image->height - 1 - y : y;
}

static uint32_t px_get(const px_format *f, const px_image *image, int x, int y)
{
	int row = px_row(f, image, y);
	const uint8_t *line = image->bytes + (size_t) row * image->stride;
	int bgr = f->channel_order == PX_CHANNELS_BGR;

	switch (f->layout) {
		case PX_LAYOUT_MONO_ROWS:
			return (line[x >> 3] >> (f->bit_order == PX_BIT_ORDER_MSB ? 7 - (x & 7) : x & 7)) & 1u;
		case PX_LAYOUT_MONO_PAGES:
			return (image->bytes[(size_t) (row >> 3) * image->stride + (size_t) x]
				>> (f->bit_order == PX_BIT_ORDER_LSB ? row & 7 : 7 - (row & 7))) & 1u;
		case PX_LAYOUT_INDEX2:
		case PX_LAYOUT_INDEX4: {
			int per_byte = 8 / f->bits;
			int slot = x % per_byte;
			int shift = (f->bit_order == PX_BIT_ORDER_MSB ? per_byte - 1 - slot : slot) * f->bits;

			return ((uint32_t) line[x / per_byte] >> shift) & ((1u << f->bits) - 1);
		}
		case PX_LAYOUT_INDEX8:
			return line[x];
		case PX_LAYOUT_RGB444: {
			const uint8_t *p = line + (size_t) (x / 2) * 3;
			uint32_t stored = (x & 1) == 0
				? ((uint32_t) p[0] << 4) | ((uint32_t) p[1] >> 4)
				: (((uint32_t) p[1] & 0x0F) << 8) | (uint32_t) p[2];

			return bgr ? px_swap444(stored) : stored;
		}
		case PX_LAYOUT_RGB565: {
			const uint8_t *p = line + (size_t) x * 2;
			uint32_t stored = f->byte_order == PX_BYTE_ORDER_MSB
				? ((uint32_t) p[0] << 8) | (uint32_t) p[1]
				: ((uint32_t) p[1] << 8) | (uint32_t) p[0];

			return bgr ? px_swap565(stored) : stored;
		}
		case PX_LAYOUT_RGB666:
		case PX_LAYOUT_RGB888: {
			const uint8_t *p = line + (size_t) x * 3;
			uint32_t mask = f->layout == PX_LAYOUT_RGB666 ? 0xFC : 0xFF;

			return (((uint32_t) p[bgr ? 2 : 0] & mask) << 16) | (((uint32_t) p[1] & mask) << 8) | ((uint32_t) p[bgr ? 0 : 2] & mask);
		}
		case PX_LAYOUT_RGBA8888: {
			const uint8_t *p = line + (size_t) x * 4;
			const uint8_t *at = px_rgba_at[f->channel_order];

			return ((uint32_t) p[at[0]] << 24) | ((uint32_t) p[at[1]] << 16) | ((uint32_t) p[at[2]] << 8) | (uint32_t) p[at[3]];
		}
		default: {
			size_t plane = image->stride * (size_t) image->height;
			int bit = f->bit_order == PX_BIT_ORDER_MSB ? 7 - (x & 7) : x & 7;
			uint32_t word = 0;

			for (int k = 0; k < f->ink_count; k++) {
				uint32_t stored = ((uint32_t) line[plane * (size_t) k + (size_t) (x >> 3)] >> bit) & 1u;

				if ((stored ^ f->inks[k].inverted) == 1u) {
					word |= 1u << k;
				}
			}
			return word;
		}
	}
}

static void px_put(const px_format *f, const px_image *image, int x, int y, uint32_t word)
{
	int row = px_row(f, image, y);
	uint8_t *line = image->bytes + (size_t) row * image->stride;
	int bgr = f->channel_order == PX_CHANNELS_BGR;

	switch (f->layout) {
		case PX_LAYOUT_MONO_ROWS:
			px_put_bit(&line[x >> 3], f->bit_order == PX_BIT_ORDER_MSB ? 7 - (x & 7) : x & 7, word & 1u);
			return;
		case PX_LAYOUT_MONO_PAGES:
			px_put_bit(&image->bytes[(size_t) (row >> 3) * image->stride + (size_t) x],
				f->bit_order == PX_BIT_ORDER_LSB ? row & 7 : 7 - (row & 7), word & 1u);
			return;
		case PX_LAYOUT_INDEX2:
		case PX_LAYOUT_INDEX4: {
			int per_byte = 8 / f->bits;
			int slot = x % per_byte;
			int shift = (f->bit_order == PX_BIT_ORDER_MSB ? per_byte - 1 - slot : slot) * f->bits;
			uint32_t mask = (1u << f->bits) - 1;
			uint8_t *p = &line[x / per_byte];

			*p = (uint8_t) ((*p & ~(mask << shift)) | ((word & mask) << shift));
			return;
		}
		case PX_LAYOUT_INDEX8:
			line[x] = (uint8_t) word;
			return;
		case PX_LAYOUT_RGB444: {
			uint8_t *p = line + (size_t) (x / 2) * 3;
			uint32_t stored = bgr ? px_swap444(word & 0xFFF) : word & 0xFFF;

			if ((x & 1) == 0) {
				p[0] = (uint8_t) (stored >> 4);
				p[1] = (uint8_t) ((p[1] & 0x0F) | ((stored & 0xF) << 4));
			} else {
				p[1] = (uint8_t) ((p[1] & 0xF0) | (stored >> 8));
				p[2] = (uint8_t) (stored & 0xFF);
			}
			return;
		}
		case PX_LAYOUT_RGB565: {
			uint8_t *p = line + (size_t) x * 2;
			uint32_t stored = bgr ? px_swap565(word & 0xFFFF) : word & 0xFFFF;

			p[f->byte_order == PX_BYTE_ORDER_MSB ? 0 : 1] = (uint8_t) (stored >> 8);
			p[f->byte_order == PX_BYTE_ORDER_MSB ? 1 : 0] = (uint8_t) (stored & 0xFF);
			return;
		}
		case PX_LAYOUT_RGB666:
		case PX_LAYOUT_RGB888: {
			uint8_t *p = line + (size_t) x * 3;
			uint32_t mask = f->layout == PX_LAYOUT_RGB666 ? 0xFC : 0xFF;

			p[bgr ? 2 : 0] = (uint8_t) ((word >> 16) & mask);
			p[1] = (uint8_t) ((word >> 8) & mask);
			p[bgr ? 0 : 2] = (uint8_t) (word & mask);
			return;
		}
		case PX_LAYOUT_RGBA8888: {
			uint8_t *p = line + (size_t) x * 4;
			const uint8_t *at = px_rgba_at[f->channel_order];

			p[at[0]] = (uint8_t) (word >> 24);
			p[at[1]] = (uint8_t) (word >> 16);
			p[at[2]] = (uint8_t) (word >> 8);
			p[at[3]] = (uint8_t) word;
			return;
		}
		default: {
			size_t plane = image->stride * (size_t) image->height;
			int bit = f->bit_order == PX_BIT_ORDER_MSB ? 7 - (x & 7) : x & 7;

			for (int k = 0; k < f->ink_count; k++) {
				px_put_bit(&line[plane * (size_t) k + (size_t) (x >> 3)], bit, ((word >> k) & 1u) ^ f->inks[k].inverted);
			}
			return;
		}
	}
}

/* A word as 0xRRGGBBAA, as stored: a premultiplied pixel stays premultiplied. */
static uint32_t px_unmap(const px_format *f, uint32_t word)
{
	if (f->mode == PX_MODE_GRAY) {
		uint32_t gray = px_widen(word, (uint32_t) f->levels[0].top);

		return (gray << 24) | (gray << 16) | (gray << 8) | 0xFFu;
	}
	if (f->mode == PX_MODE_INK) {
		for (int k = f->layout == PX_LAYOUT_PLANAR ? 1 : 0; k < f->candidates; k++) {
			uint32_t w = f->candidate_word[k];

			if (f->layout == PX_LAYOUT_PLANAR ? (word & w) != 0 : w == word) {
				return (f->candidate_rgb[k] << 8) | 0xFFu;
			}
		}
		return 0xFFFFFFFFu;
	}
	switch (f->layout) {
		case PX_LAYOUT_RGB444:
			return (((word >> 8) & 0xF) * 17u << 24) | (((word >> 4) & 0xF) * 17u << 16) | ((word & 0xF) * 17u << 8) | 0xFFu;
		case PX_LAYOUT_RGB565:
			return (px_widen((word >> 11) & 0x1F, 31) << 24) | (px_widen((word >> 5) & 0x3F, 63) << 16) | (px_widen(word & 0x1F, 31) << 8) | 0xFFu;
		case PX_LAYOUT_RGB666:
			return (px_widen((word >> 18) & 0x3F, 63) << 24) | (px_widen((word >> 10) & 0x3F, 63) << 16) | (px_widen((word >> 2) & 0x3F, 63) << 8) | 0xFFu;
		case PX_LAYOUT_RGB888:
			return ((word & 0xFFFFFFu) << 8) | 0xFFu;
		default:
			return word;
	}
}

/* A pixel of `from` put over the background: its red, green and blue as stored values. */
static inline void px_over(const px_format *from, uint32_t rgba, bool white, uint32_t rgb[3])
{
	uint32_t a = rgba & 0xFF;

	for (int c = 0; c < 3; c++) {
		uint32_t v = (rgba >> (24 - 8 * c)) & 0xFF;

		if (from->alpha == PX_ALPHA_STRAIGHT) {
			v = (v * a + (white ? 255u : 0u) * (255u - a) + 127u) / 255u;
		} else if (from->alpha == PX_ALPHA_PREMULTIPLIED && white) {
			v += 255u - a;
			v = v > 255u ? 255u : v;
		}
		rgb[c] = v;
	}
}

static inline uint32_t px_luma(const uint32_t rgb[3])
{
	return (2126u * px_linear[rgb[0]] + 7152u * px_linear[rgb[1]] + 722u * px_linear[rgb[2]] + 5000u) / 10000u;
}

/* The level at or below a linear value: the last whose linear light is not above it. */
static inline int px_level_under(const px_levels *levels, uint32_t light)
{
	int low = 0, high = levels->top;

	while (low < high) {
		int mid = (low + high + 1) / 2;

		if (levels->linear[mid] <= light) {
			low = mid;
		} else {
			high = mid - 1;
		}
	}
	return low;
}

/* The gray level for a luminance: with `ordered`, by the threshold t; without, the nearest. */
static inline int px_gray(const px_levels *levels, uint32_t light, uint32_t t, bool ordered)
{
	int k = px_level_under(levels, light);
	int64_t past, gap;

	if (k == levels->top) {
		return k;
	}
	past = (int64_t) light - levels->linear[k];
	gap = (int64_t) levels->linear[k + 1] - levels->linear[k];
	return (ordered ? past * 512 >= (2 * (int64_t) t + 1) * gap : past * 2 >= gap) ? k + 1 : k;
}

static inline uint32_t px_cell(uint32_t r, uint32_t g, uint32_t b)
{
	return ((r >> 3) << 10) | ((g >> 3) << 5) | (b >> 3);
}

/* A color's word from its levels: red, green and blue codes, or 8-bit values for 24 and 32 bits. */
static inline uint32_t px_compose(const px_format *f, uint32_t r, uint32_t g, uint32_t b)
{
	switch (f->layout) {
		case PX_LAYOUT_RGB444:
			return (r << 8) | (g << 4) | b;
		case PX_LAYOUT_RGB565:
			return (r << 11) | (g << 5) | b;
		case PX_LAYOUT_RGB666:
			return (r << 18) | (g << 10) | (b << 2);
		case PX_LAYOUT_RGB888:
			return (r << 16) | (g << 8) | b;
		default:
			return (r << 24) | (g << 16) | (b << 8) | 0xFFu;
	}
}

/* A color, as stored values, reduced to a word of `to` by the threshold t (ordered) or to the nearest. */
static uint32_t px_reduce(const px_format *to, const uint32_t rgb[3], uint32_t t, bool ordered)
{
	if (to->mode == PX_MODE_GRAY) {
		uint32_t light = px_luma(rgb);

		if (ordered) {
			return (uint32_t) px_gray(&to->levels[0], light, t, true);
		}
		return to->levels[0].nearest[px_stored_of[light]];
	}
	if (to->mode == PX_MODE_INK) {
		uint32_t at[3];

		for (int c = 0; c < 3; c++) {
			at[c] = rgb[c];
			if (ordered) {
				int32_t light = (int32_t) px_linear[rgb[c]] + ((2 * (int32_t) t - 255) * 65535) / 512;

				at[c] = px_stored_of[light < 0 ? 0 : light > 65535 ? 65535 : light];
			}
		}
		return to->candidate_word[to->ink_of[px_cell(at[0], at[1], at[2])]];
	}
	if (to->layout == PX_LAYOUT_RGB888 || to->layout == PX_LAYOUT_RGBA8888) {
		return px_compose(to, rgb[0], rgb[1], rgb[2]);
	}
	{
		uint32_t code[3];

		for (int c = 0; c < 3; c++) {
			const px_levels *levels = &to->levels[c];

			code[c] = ordered ? levels->low[rgb[c]] + (t < levels->ordered[rgb[c]] ? 1u : 0u) : levels->nearest[rgb[c]];
		}
		return px_compose(to, code[0], code[1], code[2]);
	}
}

static inline uint32_t px_threshold(int x, int y)
{
	return px_noise[(y & (PX_NOISE_SIDE - 1)) * PX_NOISE_SIDE + (x & (PX_NOISE_SIDE - 1))];
}

uint32_t px_pixel(const px_format *f, const px_image *image, int x, int y)
{
	uint32_t rgba = px_unmap(f, px_get(f, image, x, y));
	uint32_t a = rgba & 0xFF, out = a;

	if (f->alpha != PX_ALPHA_PREMULTIPLIED) {
		return rgba;
	}
	for (int c = 0; c < 3; c++) {
		uint32_t v = (rgba >> (24 - 8 * c)) & 0xFF;

		uint32_t straight = a == 0 ? 0 : (v * 255u + a / 2) / a;

		out |= (straight > 255u ? 255u : straight) << (24 - 8 * c);
	}
	return out;
}

void px_fill(const px_format *f, const px_image *image, px_rect rect, uint32_t rgba)
{
	uint32_t word;

	if (f->layout == PX_LAYOUT_RGBA8888) {
		uint32_t a = rgba & 0xFF;

		word = rgba;
		if (f->alpha == PX_ALPHA_PREMULTIPLIED) {
			word = a;
			for (int c = 0; c < 3; c++) {
				word |= ((((rgba >> (24 - 8 * c)) & 0xFF) * a + 127u) / 255u) << (24 - 8 * c);
			}
		}
	} else {
		static const px_format straight = {.layout = PX_LAYOUT_RGBA8888, .channel_order = PX_CHANNELS_RGBA, .alpha = PX_ALPHA_STRAIGHT};
		uint32_t rgb[3];

		px_over(&straight, rgba, f->white, rgb);
		word = px_reduce(f, rgb, 0, false);
	}
	for (int y = rect.y; y < rect.y + rect.height; y++) {
		for (int x = rect.x; x < rect.x + rect.width; x++) {
			px_put(f, image, x, y, word);
		}
	}
}

/*
 * The loops of their own: 32-bit premultiplied, red at byte `ri` and blue at byte `bi`, top down, into a top-down
 * target with no palette, so the background is black and a pixel's channels are read as they are.
 */
static inline void px_premultiplied_to_565(const px_image *s, const px_format *to, const px_image *d, px_rect r, bool ordered, int ri, int bi)
{
	static const uint8_t none[PX_NOISE_SIDE] = {0};
	const uint16_t *cut_r = ordered ? to->levels[0].ordered : px_no_cut;
	const uint16_t *cut_g = ordered ? to->levels[1].ordered : px_no_cut;
	const uint16_t *cut_b = ordered ? to->levels[2].ordered : px_no_cut;
	const uint8_t *low_r = ordered ? to->levels[0].low : to->levels[0].nearest;
	const uint8_t *low_g = ordered ? to->levels[1].low : to->levels[1].nearest;
	const uint8_t *low_b = ordered ? to->levels[2].low : to->levels[2].nearest;

	for (int y = r.y; y < r.y + r.height; y++) {
		const uint8_t *noise = ordered ? px_noise + (y & (PX_NOISE_SIDE - 1)) * PX_NOISE_SIDE : none;
		const uint8_t *p = s->bytes + (size_t) y * s->stride + (size_t) r.x * 4;
		uint8_t *q = d->bytes + (size_t) y * d->stride + (size_t) r.x * 2;

		for (int x = r.x; x < r.x + r.width; x++, p += 4, q += 2) {
			uint32_t t = noise[x & (PX_NOISE_SIDE - 1)];
			uint32_t cr = low_r[p[ri]] + (t < cut_r[p[ri]]);
			uint32_t cg = low_g[p[1]] + (t < cut_g[p[1]]);
			uint32_t cb = low_b[p[bi]] + (t < cut_b[p[bi]]);
			uint32_t word = (cr << 11) | (cg << 5) | cb;

			q[0] = (uint8_t) (word >> 8);
			q[1] = (uint8_t) word;
		}
	}
}

static inline void px_premultiplied_to_666(const px_image *s, const px_format *to, const px_image *d, px_rect r, bool ordered, int ri, int bi)
{
	static const uint8_t none[PX_NOISE_SIDE] = {0};
	const uint16_t *cut = ordered ? to->levels[0].ordered : px_no_cut;
	const uint8_t *low = ordered ? to->levels[0].low : to->levels[0].nearest;

	for (int y = r.y; y < r.y + r.height; y++) {
		const uint8_t *noise = ordered ? px_noise + (y & (PX_NOISE_SIDE - 1)) * PX_NOISE_SIDE : none;
		const uint8_t *p = s->bytes + (size_t) y * s->stride + (size_t) r.x * 4;
		uint8_t *q = d->bytes + (size_t) y * d->stride + (size_t) r.x * 3;

		for (int x = r.x; x < r.x + r.width; x++, p += 4, q += 3) {
			uint32_t t = noise[x & (PX_NOISE_SIDE - 1)];

			q[0] = (uint8_t) ((low[p[ri]] + (t < cut[p[ri]])) << 2);
			q[1] = (uint8_t) ((low[p[1]] + (t < cut[p[1]])) << 2);
			q[2] = (uint8_t) ((low[p[bi]] + (t < cut[p[bi]])) << 2);
		}
	}
}

static inline bool px_premultiplied_lit(const uint8_t *p, int ri, int bi, uint32_t t, bool ordered)
{
	uint32_t light = (2126u * px_linear[p[ri]] + 7152u * px_linear[p[1]] + 722u * px_linear[p[bi]] + 5000u) / 10000u;

	return ordered ? (uint64_t) light * 512u >= (2u * (uint64_t) t + 1u) * 65535u : px_stored_of[light] >= 128;
}

static inline void px_premultiplied_to_pages(const px_image *s, const px_image *d, px_rect r, bool ordered, int ri, int bi)
{
	for (int page = r.y; page < r.y + r.height; page += 8) {
		int rows = r.y + r.height - page < 8 ? r.y + r.height - page : 8;
		uint8_t keep = (uint8_t) (rows == 8 ? 0 : 0xFF << rows);
		uint8_t *q = d->bytes + (size_t) (page >> 3) * d->stride + (size_t) r.x;

		for (int x = r.x; x < r.x + r.width; x++, q++) {
			uint8_t byte = (uint8_t) (*q & keep);

			for (int i = 0; i < rows; i++) {
				int y = page + i;

				if (px_premultiplied_lit(s->bytes + (size_t) y * s->stride + (size_t) x * 4, ri, bi, px_threshold(x, y), ordered)) {
					byte |= (uint8_t) (1u << i);
				}
			}
			*q = byte;
		}
	}
}

static inline void px_premultiplied_to_rows(const px_image *s, const px_image *d, px_rect r, bool ordered, int ri, int bi)
{
	for (int y = r.y; y < r.y + r.height; y++) {
		const uint8_t *p = s->bytes + (size_t) y * s->stride + (size_t) r.x * 4;
		uint8_t *q = d->bytes + (size_t) y * d->stride + (size_t) (r.x >> 3);

		for (int x = r.x; x < r.x + r.width; x += 8, q++) {
			int count = r.x + r.width - x < 8 ? r.x + r.width - x : 8;
			uint8_t byte = (uint8_t) (*q & (count == 8 ? 0 : 0xFF >> count));

			for (int i = 0; i < count; i++, p += 4) {
				if (px_premultiplied_lit(p, ri, bi, px_threshold(x + i, y), ordered)) {
					byte |= (uint8_t) (0x80u >> i);
				}
			}
			*q = byte;
		}
	}
}

/* Which loop of its own a pair takes: 0 for none. */
static int px_own_loop(const px_format *from, const px_format *to)
{
	if (from->layout != PX_LAYOUT_RGBA8888 || from->alpha != PX_ALPHA_PREMULTIPLIED || from->scan != PX_SCAN_TOP_DOWN
			|| (from->channel_order != PX_CHANNELS_RGBA && from->channel_order != PX_CHANNELS_BGRA) || to->scan != PX_SCAN_TOP_DOWN) {
		return 0;
	}
	if (to->layout == PX_LAYOUT_RGB565 && to->channel_order == PX_CHANNELS_RGB && to->byte_order == PX_BYTE_ORDER_MSB) {
		return 1;
	}
	if (to->layout == PX_LAYOUT_RGB666 && to->channel_order == PX_CHANNELS_RGB) {
		return 2;
	}
	if (to->layout == PX_LAYOUT_MONO_PAGES && to->bit_order == PX_BIT_ORDER_LSB) {
		return 3;
	}
	if (to->layout == PX_LAYOUT_MONO_ROWS && to->bit_order == PX_BIT_ORDER_MSB) {
		return 4;
	}
	return 0;
}

static void px_mux_own(int loop, const px_format *from, const px_image *s, const px_format *to, const px_image *d, px_rect r, bool ordered)
{
	bool bgra = from->channel_order == PX_CHANNELS_BGRA;

	switch (loop) {
		case 1:
			if (bgra) {
				px_premultiplied_to_565(s, to, d, r, ordered, 2, 0);
			} else {
				px_premultiplied_to_565(s, to, d, r, ordered, 0, 2);
			}
			return;
		case 2:
			if (bgra) {
				px_premultiplied_to_666(s, to, d, r, ordered, 2, 0);
			} else {
				px_premultiplied_to_666(s, to, d, r, ordered, 0, 2);
			}
			return;
		case 3:
			if (bgra) {
				px_premultiplied_to_pages(s, d, r, ordered, 2, 0);
			} else {
				px_premultiplied_to_pages(s, d, r, ordered, 0, 2);
			}
			return;
		default:
			if (bgra) {
				px_premultiplied_to_rows(s, d, r, ordered, 2, 0);
			} else {
				px_premultiplied_to_rows(s, d, r, ordered, 0, 2);
			}
			return;
	}
}

/* Whether two formats store a pixel the same way. */
static bool px_same_storage(const px_format *a, const px_format *b)
{
	if (a->layout != b->layout || a->bit_order != b->bit_order || a->byte_order != b->byte_order || a->channel_order != b->channel_order
			|| a->scan != b->scan || a->alpha != b->alpha || a->ink_count != b->ink_count) {
		return false;
	}
	for (int k = 0; k < a->ink_count; k++) {
		if (a->inks[k].rgb != b->inks[k].rgb || a->inks[k].code != b->inks[k].code || a->inks[k].inverted != b->inks[k].inverted) {
			return false;
		}
	}
	return true;
}

void px_convert(const px_format *from, const px_image *source, px_rect rect, const px_format *to, const px_image *target)
{
	const uint8_t *at = px_rgba_at[from->channel_order], *into = px_rgba_at[to->channel_order];
	bool same = from->channel_order == to->channel_order && from->alpha == to->alpha;
	bool multiply = from->alpha == PX_ALPHA_STRAIGHT && to->alpha == PX_ALPHA_PREMULTIPLIED;
	bool divide = from->alpha == PX_ALPHA_PREMULTIPLIED && to->alpha == PX_ALPHA_STRAIGHT;

	for (int y = 0; y < rect.height; y++) {
		const uint8_t *p = source->bytes + (size_t) px_row(from, source, rect.y + y) * source->stride + (size_t) rect.x * 4;
		uint8_t *q = target->bytes + (size_t) px_row(to, target, y) * target->stride;

		if (same) {
			memcpy(q, p, (size_t) rect.width * 4);
			continue;
		}
		for (int x = 0; x < rect.width; x++, p += 4, q += 4) {
			uint32_t a = p[at[3]];

			for (int c = 0; c < 3; c++) {
				uint32_t v = p[at[c]];

				if (multiply) {
					v = (v * a + 127u) / 255u;
				} else if (divide) {
					v = a == 0 ? 0 : (v * 255u + a / 2) / a;
					v = v > 255u ? 255u : v;
				}
				q[into[c]] = (uint8_t) v;
			}
			q[into[3]] = (uint8_t) a;
		}
	}
}

void px_from_gd(const int *const *rows, const px_format *to, const px_image *target)
{
	const uint8_t *into = px_rgba_at[to->channel_order];
	bool multiply = to->alpha == PX_ALPHA_PREMULTIPLIED;

	for (int y = 0; y < target->height; y++) {
		const int *p = rows[y];
		uint8_t *q = target->bytes + (size_t) px_row(to, target, y) * target->stride;

		for (int x = 0; x < target->width; x++, q += 4) {
			uint32_t word = (uint32_t) p[x], clear = (word >> 24) & 0x7Fu, a = 255u - ((clear << 1) + (clear >> 6));

			for (int c = 0; c < 3; c++) {
				uint32_t v = (word >> (16 - 8 * c)) & 0xFFu;

				q[into[c]] = (uint8_t) (multiply ? (v * a + 127u) / 255u : v);
			}
			q[into[3]] = (uint8_t) a;
		}
	}
}

static void px_mux_rect(const px_format *from, const px_image *s, const px_format *to, const px_image *d, px_rect r, bool ordered)
{
	int loop = px_own_loop(from, to);

	if (loop != 0) {
		px_mux_own(loop, from, s, to, d, r, ordered);
		return;
	}
	for (int y = r.y; y < r.y + r.height; y++) {
		for (int x = r.x; x < r.x + r.width; x++) {
			uint32_t rgb[3];

			px_over(from, px_unmap(from, px_get(from, s, x, y)), to->white, rgb);
			px_put(to, d, x, y, px_reduce(to, rgb, ordered ? px_threshold(x, y) : 0, ordered));
		}
	}
}

static inline int32_t px_clamp_light(int32_t light)
{
	return light < 0 ? 0 : light > 65535 ? 65535 : light;
}

/* Floyd-Steinberg in linear light over the whole image: row 0 left to right, then each row the other way. */
static void px_diffuse(const px_format *from, const px_image *s, const px_format *to, const px_image *d, int32_t *carry)
{
	int width = d->width, channels = to->mode == PX_MODE_GRAY ? 1 : 3;
	bool carries = to->mode != PX_MODE_RGB || to->layout == PX_LAYOUT_RGB444 || to->layout == PX_LAYOUT_RGB565 || to->layout == PX_LAYOUT_RGB666;
	size_t room = (size_t) (width + 2) * 3;
	int32_t *here = carry, *next = carry + room;

	memset(here, 0, room * sizeof(int32_t));
	for (int y = 0; y < d->height; y++) {
		int step = (y & 1) == 0 ? 1 : -1;

		memset(next, 0, room * sizeof(int32_t));
		for (int i = 0; i < width; i++) {
			int x = step == 1 ? i : width - 1 - i;
			uint32_t rgb[3], word;
			int32_t light[3], error[3];

			px_over(from, px_unmap(from, px_get(from, s, x, y)), to->white, rgb);
			if (!carries) {
				px_put(to, d, x, y, px_reduce(to, rgb, 0, false));
				continue;
			}
			if (to->mode == PX_MODE_GRAY) {
				const px_levels *levels = &to->levels[0];
				int k;

				light[0] = px_clamp_light((int32_t) px_luma(rgb) + here[(size_t) (x + 1) * 3]);
				k = px_gray(levels, (uint32_t) light[0], 0, false);
				error[0] = light[0] - levels->linear[k];
				word = (uint32_t) k;
			} else if (to->mode == PX_MODE_INK) {
				uint32_t at[3], rgb_of;
				int ink;

				for (int c = 0; c < 3; c++) {
					light[c] = px_clamp_light((int32_t) px_linear[rgb[c]] + here[(size_t) (x + 1) * 3 + (size_t) c]);
					at[c] = px_stored_of[light[c]];
				}
				ink = to->ink_of[px_cell(at[0], at[1], at[2])];
				rgb_of = to->candidate_rgb[ink];
				for (int c = 0; c < 3; c++) {
					error[c] = light[c] - px_linear[(rgb_of >> (16 - 8 * c)) & 0xFF];
				}
				word = to->candidate_word[ink];
			} else {
				uint32_t code[3];

				for (int c = 0; c < 3; c++) {
					const px_levels *levels = &to->levels[c];

					light[c] = px_clamp_light((int32_t) px_linear[rgb[c]] + here[(size_t) (x + 1) * 3 + (size_t) c]);
					code[c] = (uint32_t) px_gray(levels, (uint32_t) light[c], 0, false);
					error[c] = light[c] - levels->linear[code[c]];
				}
				word = px_compose(to, code[0], code[1], code[2]);
			}
			px_put(to, d, x, y, word);
			for (int c = 0; c < channels; c++) {
				int32_t e1 = error[c] / 16, e3 = error[c] * 3 / 16, e5 = error[c] * 5 / 16, e7 = error[c] - e1 - e3 - e5;

				here[(size_t) (x + 1 + step) * 3 + (size_t) c] += e7;
				next[(size_t) (x + 1 - step) * 3 + (size_t) c] += e3;
				next[(size_t) (x + 1) * 3 + (size_t) c] += e5;
				next[(size_t) (x + 1 + step) * 3 + (size_t) c] += e1;
			}
		}
		{
			int32_t *swap = here;

			here = next;
			next = swap;
		}
	}
}

void px_mux(const px_format *from, const px_image *source, const px_format *to, const px_image *target,
	const px_rect *rects, size_t count, int dither, int32_t *carry, px_rect *written, size_t *written_count)
{
	if (px_same_storage(from, to)) {
		/* The same bytes on both sides: each grown rect is copied word for word, under every dither. */
		for (size_t i = 0; i < count; i++) {
			written[i] = px_grow(to, target->width, target->height, rects[i]);
			for (int y = written[i].y; y < written[i].y + written[i].height; y++) {
				for (int x = written[i].x; x < written[i].x + written[i].width; x++) {
					px_put(to, target, x, y, px_get(from, source, x, y));
				}
			}
		}
		*written_count = count;
		return;
	}
	if (count == 0) {
		*written_count = 0;
		return;
	}
	if (dither == PX_DITHER_DIFFUSED) {
		px_diffuse(from, source, to, target, carry);
		written[0] = (px_rect) {0, 0, target->width, target->height};
		*written_count = 1;
		return;
	}
	for (size_t i = 0; i < count; i++) {
		written[i] = px_grow(to, target->width, target->height, rects[i]);
		px_mux_rect(from, source, to, target, written[i], dither == PX_DITHER_ORDERED);
	}
	*written_count = count;
}
