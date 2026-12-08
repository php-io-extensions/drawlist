<?php

/** @generate-class-entries */

/**
 * DrawListException's code: there is no point to start from: lineTo(), quadTo() or cubicTo()
 * came before any moveTo(). $what is the method, $value 0.
 *
 * @var int
 * @cvalue DL_NO_START
 */
const DRAW_LIST_NO_START = UNKNOWN;

/**
 * DrawListException's code: a number is not finite, as given or as arithmetic on it left it.
 * $what is the argument's name ('matrix' for a product of matrices), $value the number.
 *
 * @var int
 * @cvalue DL_NOT_FINITE
 */
const DRAW_LIST_NOT_FINITE = UNKNOWN;

/**
 * DrawListException's code: a number is finite and outside what its argument takes: a width,
 * a dash or a reach below 0, a miter limit below 1, an opacity or a component outside 0..1,
 * an image's size below 1, a part outside its image, offsets that fall, a radius of 0 or less, two gradient points that are one, or a number that
 * is none of the constants asked for. $what is the argument's name, $value the number.
 *
 * @var int
 * @cvalue DL_OUT_OF_RANGE
 */
const DRAW_LIST_OUT_OF_RANGE = UNKNOWN;

/**
 * DrawListException's code: a recording's save() and restore() calls do not pair. $what is
 * 'restore' when one came with no save() open before it, 'save' when a save() was left open.
 *
 * @var int
 * @cvalue DL_UNPAIRED
 */
const DRAW_LIST_UNPAIRED = UNKNOWN;

/**
 * DrawListException's code: attach() was given a node that a group already holds.
 * $what is 'child'.
 *
 * @var int
 * @cvalue DL_HELD
 */
const DRAW_LIST_HELD = UNKNOWN;

/**
 * DrawListException's code: attach() was given the group itself, or a group it is under.
 * $what is 'child'.
 *
 * @var int
 * @cvalue DL_UNDER_ITSELF
 */
const DRAW_LIST_UNDER_ITSELF = UNKNOWN;

/**
 * DrawListException's code: a gradient's geometry or stops are not laid out as asked: the wrong
 * count, no stop, or an entry that is not numbers; or an image's part is not four ints. $what is
 * 'geometry', 'stops', 'dashes' or 'part', $value the entry's place; the count, for a part of too
 * many or too few.
 *
 * @var int
 * @cvalue DL_BAD_LIST
 */
const DRAW_LIST_BAD_LIST = UNKNOWN;

/**
 * DrawListException's code: the machine has no memory for an image. $what is 'size', $value the bytes it takes.
 *
 * @var int
 * @cvalue DL_NO_MEMORY
 */
const DRAW_LIST_NO_MEMORY = UNKNOWN;

/**
 * A fill covers what its path winds around a net number of times other than zero.
 *
 * @var int
 * @cvalue DL_FILL_NON_ZERO
 */
const DRAW_FILL_NON_ZERO = UNKNOWN;

/**
 * A fill covers what a line from it crosses the path an odd number of times to reach.
 *
 * @var int
 * @cvalue DL_FILL_EVEN_ODD
 */
const DRAW_FILL_EVEN_ODD = UNKNOWN;

/**
 * A stroke stops square at the end of an open subpath.
 *
 * @var int
 * @cvalue DL_CAP_BUTT
 */
const DRAW_CAP_BUTT = UNKNOWN;

/**
 * A half circle is added past the end.
 *
 * @var int
 * @cvalue DL_CAP_ROUND
 */
const DRAW_CAP_ROUND = UNKNOWN;

/**
 * A half square is added past the end.
 *
 * @var int
 * @cvalue DL_CAP_SQUARE
 */
const DRAW_CAP_SQUARE = UNKNOWN;

/**
 * The outer edges meet in a point, until the miter limit cuts it.
 *
 * @var int
 * @cvalue DL_JOIN_MITER
 */
const DRAW_JOIN_MITER = UNKNOWN;

/**
 * The corner is an arc.
 *
 * @var int
 * @cvalue DL_JOIN_ROUND
 */
const DRAW_JOIN_ROUND = UNKNOWN;

/**
 * The corner is cut off straight.
 *
 * @var int
 * @cvalue DL_JOIN_BEVEL
 */
const DRAW_JOIN_BEVEL = UNKNOWN;

/**
 * Past its ends a gradient keeps its end colors.
 *
 * @var int
 * @cvalue DL_SPREAD_PAD
 */
const DRAW_SPREAD_PAD = UNKNOWN;

/**
 * Past its ends a gradient starts over.
 *
 * @var int
 * @cvalue DL_SPREAD_REPEAT
 */
const DRAW_SPREAD_REPEAT = UNKNOWN;

/**
 * Past its ends a gradient runs back, then forward again.
 *
 * @var int
 * @cvalue DL_SPREAD_REFLECT
 */
const DRAW_SPREAD_REFLECT = UNKNOWN;

/**
 * A gradient along the line from one point to another.
 *
 * @var int
 * @cvalue DL_GRADIENT_LINEAR
 */
const DRAW_GRADIENT_LINEAR = UNKNOWN;

/**
 * A gradient out from a center to a radius.
 *
 * @var int
 * @cvalue DL_GRADIENT_RADIAL
 */
const DRAW_GRADIENT_RADIAL = UNKNOWN;

/**
 * An image under a matrix is asked for smooth, its pixels blended.
 *
 * @var int
 * @cvalue DL_SAMPLING_SMOOTH
 */
const DRAW_SAMPLING_SMOOTH = UNKNOWN;

/**
 * An image under a matrix is asked for by its nearest pixels.
 *
 * @var int
 * @cvalue DL_SAMPLING_NEAREST
 */
const DRAW_SAMPLING_NEAREST = UNKNOWN;

/**
 * 1 bit a pixel, 1 lit (white), rows padded to a byte.
 *
 * @var int
 * @cvalue PX_LAYOUT_MONO_ROWS
 */
const MUX_LAYOUT_MONO_ROWS = UNKNOWN;

/**
 * 1 bit a pixel, one byte a column for each page of 8 rows.
 *
 * @var int
 * @cvalue PX_LAYOUT_MONO_PAGES
 */
const MUX_LAYOUT_MONO_PAGES = UNKNOWN;

/**
 * 2 bits a pixel: a gray level, or an ink's code with a palette. Rows padded to a byte.
 *
 * @var int
 * @cvalue PX_LAYOUT_INDEX2
 */
const MUX_LAYOUT_INDEX2 = UNKNOWN;

/**
 * 4 bits a pixel: a gray level, or an ink's code with a palette. Rows padded to a byte.
 *
 * @var int
 * @cvalue PX_LAYOUT_INDEX4
 */
const MUX_LAYOUT_INDEX4 = UNKNOWN;

/**
 * 8 bits a pixel: a gray level, or an ink's code with a palette.
 *
 * @var int
 * @cvalue PX_LAYOUT_INDEX8
 */
const MUX_LAYOUT_INDEX8 = UNKNOWN;

/**
 * 12-bit color, two pixels in three bytes.
 *
 * @var int
 * @cvalue PX_LAYOUT_RGB444
 */
const MUX_LAYOUT_RGB444 = UNKNOWN;

/**
 * 16-bit color: 5 bits red, 6 green, 5 blue.
 *
 * @var int
 * @cvalue PX_LAYOUT_RGB565
 */
const MUX_LAYOUT_RGB565 = UNKNOWN;

/**
 * 18-bit color: three bytes, six bits at the top of each.
 *
 * @var int
 * @cvalue PX_LAYOUT_RGB666
 */
const MUX_LAYOUT_RGB666 = UNKNOWN;

/**
 * 24-bit color, three bytes.
 *
 * @var int
 * @cvalue PX_LAYOUT_RGB888
 */
const MUX_LAYOUT_RGB888 = UNKNOWN;

/**
 * 32-bit color with alpha, four bytes.
 *
 * @var int
 * @cvalue PX_LAYOUT_RGBA8888
 */
const MUX_LAYOUT_RGBA8888 = UNKNOWN;

/**
 * One 1-bit plane an ink of the palette, each packed as 1-bit rows; a pixel with no plane set is paper, white.
 *
 * @var int
 * @cvalue PX_LAYOUT_PLANAR
 */
const MUX_LAYOUT_PLANAR = UNKNOWN;

/**
 * The first pixel of a byte in its highest bits: the leftmost, or the top row of a page.
 *
 * @var int
 * @cvalue PX_BIT_ORDER_MSB
 */
const MUX_BIT_ORDER_MSB = UNKNOWN;

/**
 * The first pixel of a byte in its lowest bits. Only for layouts that pack pixels into part of a byte.
 *
 * @var int
 * @cvalue PX_BIT_ORDER_LSB
 */
const MUX_BIT_ORDER_LSB = UNKNOWN;

/**
 * The high byte of a 16-bit pixel first.
 *
 * @var int
 * @cvalue PX_BYTE_ORDER_MSB
 */
const MUX_BYTE_ORDER_MSB = UNKNOWN;

/**
 * The low byte of a 16-bit pixel first. Only for MUX_LAYOUT_RGB565.
 *
 * @var int
 * @cvalue PX_BYTE_ORDER_LSB
 */
const MUX_BYTE_ORDER_LSB = UNKNOWN;

/**
 * Red first. The order of every layout with no channels.
 *
 * @var int
 * @cvalue PX_CHANNELS_RGB
 */
const MUX_CHANNELS_RGB = UNKNOWN;

/**
 * Blue first, in a 12 to 24-bit layout.
 *
 * @var int
 * @cvalue PX_CHANNELS_BGR
 */
const MUX_CHANNELS_BGR = UNKNOWN;

/**
 * Bytes red, green, blue, alpha, in a 32-bit layout.
 *
 * @var int
 * @cvalue PX_CHANNELS_RGBA
 */
const MUX_CHANNELS_RGBA = UNKNOWN;

/**
 * Bytes blue, green, red, alpha, in a 32-bit layout.
 *
 * @var int
 * @cvalue PX_CHANNELS_BGRA
 */
const MUX_CHANNELS_BGRA = UNKNOWN;

/**
 * Bytes alpha, red, green, blue, in a 32-bit layout.
 *
 * @var int
 * @cvalue PX_CHANNELS_ARGB
 */
const MUX_CHANNELS_ARGB = UNKNOWN;

/**
 * Bytes alpha, blue, green, red, in a 32-bit layout.
 *
 * @var int
 * @cvalue PX_CHANNELS_ABGR
 */
const MUX_CHANNELS_ABGR = UNKNOWN;

/**
 * The top row is stored first.
 *
 * @var int
 * @cvalue PX_SCAN_TOP_DOWN
 */
const MUX_SCAN_TOP_DOWN = UNKNOWN;

/**
 * The bottom row is stored first.
 *
 * @var int
 * @cvalue PX_SCAN_BOTTOM_UP
 */
const MUX_SCAN_BOTTOM_UP = UNKNOWN;

/**
 * No alpha: every layout but MUX_LAYOUT_RGBA8888.
 *
 * @var int
 * @cvalue PX_ALPHA_NONE
 */
const MUX_ALPHA_NONE = UNKNOWN;

/**
 * A 32-bit pixel's color is not multiplied by its alpha.
 *
 * @var int
 * @cvalue PX_ALPHA_STRAIGHT
 */
const MUX_ALPHA_STRAIGHT = UNKNOWN;

/**
 * A 32-bit pixel's color is multiplied by its alpha.
 *
 * @var int
 * @cvalue PX_ALPHA_PREMULTIPLIED
 */
const MUX_ALPHA_PREMULTIPLIED = UNKNOWN;

/**
 * Each pixel to its nearest level or ink.
 *
 * @var int
 * @cvalue PX_DITHER_NONE
 */
const MUX_DITHER_NONE = UNKNOWN;

/**
 * Each pixel by a threshold from a fixed blue-noise tile at its place on the image: a rect muxed alone gives the bytes it has in a whole image.
 *
 * @var int
 * @cvalue PX_DITHER_ORDERED
 */
const MUX_DITHER_ORDERED = UNKNOWN;

/**
 * Floyd-Steinberg: with at least one rect, the whole image is muxed and answered once, whatever the rects' extent.
 * Two formats of the same bytes are copied rect by rect instead, as under every dither.
 *
 * @var int
 * @cvalue PX_DITHER_DIFFUSED
 */
const MUX_DITHER_DIFFUSED = UNKNOWN;

/**
 * Converts the pixels of the image at $fromAddress inside each rect into the image at $toAddress, in $to's
 * format. Both images are $width by $height. Each rect is grown first to what $to can address; the grown rects
 * are answered, one for each given, in order. When $from and $to hold the same bytes, each grown rect is copied
 * word for word under every dither, with nothing reduced and no alpha laid. Otherwise, with MUX_DITHER_DIFFUSED
 * and at least one rect, the whole image is muxed and answered once, whatever the rects' extent. No rects do no
 * work and answer []. The addresses are the caller's memory, checked only for 0.
 *
 * @param array $rects A list of [x, y, width, height], each inside the image and not empty.
 * @return list<array{int, int, int, int}> x, y, width, height
 *
 * @throws DrawListException When an address is 0, a size, a stride, a rect or the dither is refused.
 * @throws Error When a format was never constructed.
 */
function mux_rects(MuxFormat $from, int $fromAddress, int $fromStride, MuxFormat $to, int $toAddress, int $toStride, int $width, int $height, array $rects, int $dither): array {}

/**
 * The pixels of the image at $address inside the rect, in $to's format, in a new image of the rect's size. Both
 * formats are 32-bit, and the alpha is kept: no background is laid. The address is the caller's memory, checked only
 * for 0.
 *
 * @param array $rect [x, y, width, height], inside the image and not empty.
 *
 * @throws DrawListException When a format is not 32-bit, the address is 0, the size, the stride or the rect is
 *                           refused, or there is no memory for the new image.
 * @throws Error When a format was never constructed.
 */
function mux_convert(MuxFormat $from, int $address, int $stride, int $width, int $height, array $rect, MuxFormat $to): MuxImage {}

#ifdef DRAWLIST_GD
/**
 * A truecolor GdImage's pixels, in $to's format, in a new image of its size, with their alpha: gd's 7 bits of it as 8.
 * $to is 32-bit. The function is there when the extension was built with libgd's header and gd is loaded.
 *
 * @throws DrawListException When $image has a palette or a side past 65535, $to is not 32-bit, or there is no memory
 *                           for the new image.
 * @throws Error When $to was never constructed.
 */
function mux_gd(GdImage $image, MuxFormat $to): MuxImage {}
#endif

/**
 * The pixel at (x, y) of the image at $address as 0xRRGGBBAA, straight.
 *
 * @throws DrawListException When the address is 0, or the size, the stride or the point is refused.
 * @throws Error When the format was never constructed.
 */
function mux_pixel(MuxFormat $format, int $address, int $stride, int $width, int $height, int $x, int $y): int {}

/**
 * One straight 0xRRGGBBAA color into every pixel of a rect of the image at $address: as it is into a 32-bit
 * format, put over the background and reduced to the nearest level or ink into any other.
 *
 * @param array $rect [x, y, width, height], inside the image and not empty.
 *
 * @throws DrawListException When the address is 0, or the size, the stride, the rect or the color is refused.
 * @throws Error When the format was never constructed.
 */
function mux_fill(MuxFormat $format, int $address, int $stride, int $width, int $height, array $rect, int $rgba): void {}
