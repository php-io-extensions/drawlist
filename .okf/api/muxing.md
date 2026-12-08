---
type: API
title: Muxing
description: MuxFormat, MuxImage, mux_rects(), mux_convert(), mux_gd(), mux_pixel(), mux_fill(), the MUX_* constants, and every step of a conversion.
resource: src/pixels.c
tags: [pixels, formats, dither, oklab, c]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-08T04:39:14Z }
sources:
  - id: stubs
    resource: stubs/
    title: MuxFormat, MuxImage and drawlist stubs
  - id: core
    resource: src/pixels.c
    title: pixels.c
  - id: tables
    resource: tools/pixel-tables.php
    title: pixel-tables.php
---

# Overview

The extension's second job: converting pixels from one format to another in memory at an address. Pixels never cross as a PHP string or array; a call takes addresses and strides and answers rects, an image, one pixel, or nothing.[^stubs]

Every step is integer arithmetic on fixed tables, written down here exactly enough for another implementation to give the same bytes. A change to a step needs its reason, and its tests work the expected bytes by hand.

| | What it is |
|---|---|
| `MuxFormat(layout, bitOrder, byteOrder, channelOrder, scan, alpha, palette)` | how pixels are stored; with a palette, holds the table from color to ink. Cannot be cloned |
| `MuxImage(format, width, height)` | zeroed memory, freed with the object, and not counted by PHP's memory limit: `address()`, `stride()`, `size()`. Rows are packed; the planes of a planar image follow each other, `stride × height` bytes each. Cannot be cloned |
| `mux_rects(from, fromAddress, fromStride, to, toAddress, toStride, width, height, rects, dither)` | converts the pixels inside each `[x, y, width, height]`; answers the rects written |
| `mux_convert(from, address, stride, width, height, rect, to)` | the 32-bit pixels inside one `[x, y, width, height]` in another 32-bit format, the alpha kept, in a new `MuxImage` of the rect's size |
| `mux_gd(image, to)` | a truecolor `GdImage`'s pixels in a 32-bit format, with their alpha, in a new `MuxImage` of its size |
| `mux_pixel(format, address, stride, width, height, x, y)` | one pixel as `0xRRGGBBAA`, straight |
| `mux_fill(format, address, stride, width, height, rect, rgba)` | one straight `0xRRGGBBAA` into every pixel of a rect |

An address is the caller's memory, checked only for 0. A stride is at least the packed row: bytes from one row to the next, from one page row to the next for 1-bit pages, of one plane for planes.

# Formats

| Layout | Word | Packed row |
|---|---|---|
| `MUX_LAYOUT_MONO_ROWS` | 0 or 1, 1 lit (white) | ⌈w / 8⌉ |
| `MUX_LAYOUT_MONO_PAGES` | 0 or 1; one byte a column for each 8 rows | w, for each page |
| `MUX_LAYOUT_INDEX2`, `_INDEX4`, `_INDEX8` | a gray level, or an ink's code with a palette | ⌈w · bits / 8⌉ |
| `MUX_LAYOUT_RGB444` | `0xRGB`, two pixels in three bytes | ⌈w / 2⌉ · 3 |
| `MUX_LAYOUT_RGB565` | 5, 6, 5 bits | 2w |
| `MUX_LAYOUT_RGB666` | three bytes, six bits at the top of each | 3w |
| `MUX_LAYOUT_RGB888` | three bytes | 3w |
| `MUX_LAYOUT_RGBA8888` | four bytes | 4w |
| `MUX_LAYOUT_PLANAR` | one 1-bit plane an ink, each as 1-bit rows; no plane set is paper, white | ⌈w / 8⌉ |

The constants are 0 to 10 in that order. A part a layout does not read has one value only, so two formats of the same bytes are spelled alike; any other value is refused, naming the part:

| Part | Constants | Read by | Else only |
|---|---|---|---|
| `bitOrder` | `MUX_BIT_ORDER_MSB` (0), `_LSB` (1): the first pixel of a byte in its highest or lowest bits | 1-bit rows, 1-bit pages, 2- and 4-bit index, planes | MSB |
| `byteOrder` | `MUX_BYTE_ORDER_MSB` (0), `_LSB` (1) | 16-bit color | MSB |
| `channelOrder` | `MUX_CHANNELS_RGB` (0), `_BGR` (1) for 12 to 24 bits; `_RGBA`, `_BGRA`, `_ARGB`, `_ABGR` (2 to 5), the byte order of a 32-bit pixel | the color layouts | RGB |
| `scan` | `MUX_SCAN_TOP_DOWN` (0), `_BOTTOM_UP` (1): which row is stored first | every layout | |
| `alpha` | `MUX_ALPHA_NONE` (0), `_STRAIGHT` (1), `_PREMULTIPLIED` (2) | 32 bits, which takes STRAIGHT or PREMULTIPLIED | NONE |

1-bit pages store row `r` of a page in bit `r` (LSB) or `7 − r` (MSB) of the column's byte; under a bottom-up scan, rows count from the bottom.

# Memory layout

Pixel `(x, y)` is on image row `y`, counted from the top. It is stored on row `s = y`, or `s = height − 1 − y` under `MUX_SCAN_BOTTOM_UP`, at byte `s · stride` of the memory, for every layout. Below, bit 7 is a byte's highest bit, and bytes are listed in memory order. Each pixel's bits are written alone: a write keeps every other bit of its bytes.

| Layout | Where pixel `x` of stored row `s` lies |
|---|---|
| 1-bit rows | byte `s · stride + ⌊x / 8⌋`, bit `7 − (x mod 8)` (MSB) or `x mod 8` (LSB) |
| 1-bit pages | byte `⌊s / 8⌋ · stride + x`, bit `s mod 8` (LSB) or `7 − (s mod 8)` (MSB) |
| 2- and 4-bit index | byte `s · stride + ⌊x / n⌋`, `n = 8 / bits` pixels a byte; slot `j = x mod n` holds bits `[(n − 1 − j) · bits, + bits)` (MSB: the first pixel in the high bits) or `[j · bits, + bits)` (LSB) |
| 8-bit index | byte `s · stride + x` |
| 12-bit color | pixels `2i` and `2i + 1` share bytes `b0 b1 b2` at `s · stride + 3i`. With the channels `P = R, Q = G, U = B` (RGB) or `P = B, Q = G, U = R` (BGR), each a 4-bit code: `b0 = P(2i) << 4 \| Q(2i)`, `b1 = U(2i) << 4 \| P(2i + 1)`, `b2 = Q(2i + 1) << 4 \| U(2i + 1)` |
| 16-bit color | the word `R << 11 \| G << 5 \| B` (RGB: red in bits 15..11, green 10..5, blue 4..0) or `B << 11 \| G << 5 \| R` (BGR: red and blue swap places, green stays), at byte `s · stride + 2x`: high byte first (MSB) or low byte first (LSB) |
| 18-bit color | three bytes at `s · stride + 3x`: `R << 2, G << 2, B << 2` (RGB) or `B << 2, G << 2, R << 2` (BGR), each a 6-bit code; the low two bits of each byte are written 0 and not read |
| 24-bit color | three bytes at `s · stride + 3x`: `R, G, B` (RGB) or `B, G, R` (BGR) |
| 32-bit | four bytes at `s · stride + 4x`: `R G B A` (RGBA), `B G R A` (BGRA), `A R G B` (ARGB), `A B G R` (ABGR) |
| planes | plane `k` starts at byte `k · stride · height`; in it, as 1-bit rows. The bit stored is 1 where ink `k` is set, inverted for an inverted ink |

A word of 12 to 24 bits below is its value in the RGB order: `R << 8 \| G << 4 \| B` at 12 bits, `R << 11 \| G << 5 \| B` at 16, `R << 18 \| G << 10 \| B << 2` at 18 and `R << 16 \| G << 8 \| B` at 24; BGR changes only where the channels are stored, as in the table. A word of planes is a bit for each ink, bit `k` for ink `k`, set where its plane holds 1 for an ink not inverted and 0 for an inverted one.

**The palette.** A list of inks `[int 0xRRGGBB, bool inverted, int code]`. Its capacity is 16 inks: a seventeenth is refused, naming the count. Only index layouts and planes take one; planes need one. In an index layout each ink has its own code, below 2^bits, and no more inks than the codes; `inverted` is false. In planes, ink `k` owns plane `k`, stored as 0 where it is set when `inverted`; its code is 0. An index layout with no palette is gray: 2^bits levels, 0 to T = 2^bits − 1.

**Reading a word back** (`mux_pixel()` and every source): gray level `k` of top `T` is `round(k / T · 255)` = `(k · 510 + T) / (2T)` in each channel; mono is gray of top 1. An ink's code reads as its color, a code of no ink as white. In planes, the lowest set plane's ink, none as paper (white). 12-bit channels read `k · 17`, 5- and 6-bit channels the gray formula with top 31 or 63, 8-bit as stored; a format with no alpha reads with alpha 255 (`AA` is `0xFF`). A straight 32-bit pixel reads as stored. A premultiplied pixel reads back straight: `(c · 255 + a / 2) / a`, capped at 255 where a color exceeds its alpha, and `0x00000000` where `a` is 0.

# Tables

Three fixed tables, committed in `src/pixel_tables.c` and made by `tools/pixel-tables.php`.[^tables] No implementation runs the script; the tables are data.

| Table | Entries | What it holds | SHA-256 of its bytes |
|---|---|---|---|
| `px_linear` | 256 | stored value `v` to linear light: `c = v / 255`, `c / 12.92` when `c ≤ 0.04045`, else `((c + 0.055) / 1.055)^2.4`; times 65535, rounded half away from zero | `fdb7af3c01815a2118db8e50aac3c2304205ccc3f381f8976c588642c1aa60b6` (16-bit little-endian) |
| `px_stored_of` | 65536 | linear light to the stored value whose `px_linear` entry is nearest; a tie goes to the lower value | `fb438bba8864c7babfd42d36d9cac04835dce5a6725c13cfa0a184f0107dece1` |
| `px_noise` | 64 × 64 | blue-noise thresholds, rows top to bottom | `7901306cb7f24967a608a053a5b6b45ecc7c8231d67e3e2e5e37ad2764c6086a` |

The tile is void-and-cluster on a torus, with seed 1 (`mt_srand(1, MT_RAND_MT19937)`), sigma 1.5 and a starting pattern of 409 of 4096 cells; the script's header gives each phase, and it takes the three as arguments with those defaults. A cell's rank 0..4095 becomes its threshold by dividing by 16, rounded down, so each threshold 0..255 appears 16 times.

# How it converts

A pixel's red, green and blue below are stored values 0..255, and `lin(v)` is `px_linear[v]`. Division is integer division, truncating toward zero, unless it says floor.

1. **The same format is copied.** When the source's format and the target's hold the same bytes (every part and every ink equal: layout, bit order, byte order, channel order, scan, alpha, and each ink's color, inverted and code, in order), the pixels of each rect, grown as step 9 says, are copied word for word, and the grown rects are answered. Nothing is reduced, so nothing is dithered and no alpha is laid, for a format with an alpha too: an equal format means the same thing on both sides. This holds under every dither; under `MUX_DITHER_DIFFUSED` it copies the rects, grown, not the whole image, since a copy has no neighbor to depend on. A copy reads and writes each pixel as the memory layout gives it: 18-bit color reads each byte with the mask `0xFC` and writes it with the same mask, so the low two bits of each target byte are 0; 32-bit copies all four bytes as stored, premultiplied or straight; a bit layout copies the pixel's bits and keeps the rest of its bytes.
2. **Alpha lands on a background.** The background is white when the target is planes (it has paper) or its palette holds `0xFFFFFF`, black otherwise. A straight source channel becomes `(c · a + B · (255 − a) + 127) / 255`, B 255 or 0; a premultiplied one `c + (255 − a)` over white, capped at 255, and `c` over black. This is worked in stored values, not linear light: drawing libraries blend and premultiply in stored values, so a premultiplied pixel can only be put over a background correctly in that same space, and a translucent pixel then looks the same muxed as composited on a screen. A source with no alpha is read as it is. A target with an alpha is given 255, in its own kind.
3. **Levels.** A channel of `T + 1` levels (15, 31 or 63 for 12, 16 and 18 bits; 24 and 32 bits are not reduced) has level values `round(k / T · 255)` as above. A gray target reduces luminance: `Y = (2126 · lin(r) + 7152 · lin(g) + 722 · lin(b) + 5000) / 10000`.
4. **Inks.** The candidates are the paper first (planes only, white, word 0), then the palette in its order (word: the code, or bit `k` for plane `k`). The table from color to ink has 32768 cells, one for each 5-bit red, green and blue; cell `(r5, g5, b5)` stands for the color `(i << 3) | (i >> 2)` in each channel, and holds the candidate nearest it in Oklab. An earlier candidate wins a tie; a later one must be strictly nearer. It is built once, when the `MuxFormat` is made. A color's cell is `(r >> 3, g >> 3, b >> 3)`.
5. **Oklab in integers.** For a color: `L_i = lin` of each channel; `lms_i = floor((M1[i][0] · L_r + M1[i][1] · L_g + M1[i][2] · L_b) / 65536)`; `root_i = floor(cbrt(lms_i · 2^32))`, found by bisection over 0..2^17; `lab_i = floor((M2[i][0] · root_0 + M2[i][1] · root_1 + M2[i][2] · root_2) / 65536)`, floor division for negatives too. Distance is the sum of the squared differences, in 64 bits.

   M1 = `[[27015, 35149, 3372], [13887, 44611, 7038], [5787, 18463, 41286]]`, M2 = `[[13792, 52011, -267], [129630, -159160, 29530], [1698, 51300, -52998]]`: Ottosson's two matrices times 65536, rounded to nearest, except M1[1][1] (44610.5 → 44611 rather than 44610) and M2[2][2] (−52997.4 → −52998). With those two, every row of M1 sums to 65536 and the second and third rows of M2 to 0, so a gray has equal `l`, `m` and `s`, equal roots, and `a = b = 0` exactly: a gray has no hue by construction. Each moves less than one unit from its true value.

   Why a gray has `a = b = 0`: a gray has `L_r = L_g = L_b = L`, so `lms_i = floor(L · (M1[i][0] + M1[i][1] + M1[i][2]) / 65536) = floor(L · 65536 / 65536) = L` for each row; the three are equal, so the three roots are one value `R`. Then `lab_i = floor(R · (M2[i][0] + M2[i][1] + M2[i][2]) / 65536)`, and the second and third rows sum to 0, so `a = b = floor(0) = 0`. The steps are integer and exact at each line, so this holds for every stored gray, with no rounding to lean on.
6. **`MUX_DITHER_NONE`**: the level that looks nearest, in stored values. A channel's level is `(v · T + 127) / 255`. A gray or 1-bit target takes `Y`, back to a stored value by `px_stored_of`, then the same formula (1-bit: white from 128). An ink: the cell of the color, then its candidate.
7. **`MUX_DITHER_ORDERED`**: `t = px_noise[(y mod 64) · 64 + (x mod 64)]`, x and y the pixel's place on the image (y counted from the top, whatever the scan). A pixel depends on nothing but itself, so a rect muxed alone gives the same bytes as inside a whole image. Worked in linear light, by one step of the target:
   * a channel of 12 to 18 bits: `k`, the highest level whose value is not above `v`; the level above is taken when `k < T` and `(lin(v) − lin(level k)) · 512 ≥ (2t + 1) · (lin(level k + 1) − lin(level k))`.
   * gray and 1-bit: the same on `Y`, with the levels' `lin` values; 1-bit is the full range, lit when `Y · 512 ≥ (2t + 1) · 65535`.
   * an ink: each channel `lin(c) + (2t − 255) · 65535 / 512`, clamped to 0..65535, back to a stored value by `px_stored_of`; then the cell and its candidate. One `t` serves all three channels: the step of a palette is the full range.
8. **`MUX_DITHER_DIFFUSED`**: Floyd-Steinberg in linear light over the whole image; the rects are checked, and their extent is not read: with at least one rect, `[[0, 0, width, height]]` is answered. Row 0 runs left to right, each next row the other way: image row `y` (counted from the top, whatever the scan) runs left to right when `y` is even. The error carried to a pixel starts at 0 for every pixel; a pixel's carried error is the sum of the shares given to it. At a pixel, the light (`Y` for gray and 1-bit, else each channel's `lin`) plus the error carried to it is clamped to 0..65535; the level is the nearest in linear light (above `k` when `2 · (light − lin(level k)) ≥ lin(level k + 1) − lin(level k)`), an ink the candidate of the cell of `px_stored_of` of each channel. The error is the clamped light (the light plus the carried error, after the clamp) minus the linear light of what was chosen: `lin(level k)` of the level, or for an ink `lin` of each channel of the ink's color, the paper's being 255. Gray and 1-bit carry one error, the others one for each of red, green and blue. Its parts are `e1 = e / 16`, `e3 = 3e / 16`, `e5 = 5e / 16`, each truncated, and `e7 = e − e1 − e3 − e5`: e7 to the next pixel in the row's direction, e3 behind it on the next row, e5 below, e1 ahead of it on the next row. A share whose pixel is outside the image (left of column 0, right of the last column, or below the last row) is dropped; no other pixel gets it. A 24- or 32-bit target carries nothing: each pixel is written as under `MUX_DITHER_NONE`.
9. **A rect grows** to what the target can address before it is written, inside the image, and the grown rect is what is answered: 1-bit pages, stored rows in eights; 1-bit rows and planes, columns in eights; 2-bit index, columns in fours; 4-bit index and 12-bit color, columns in twos; every whole-byte layout, not at all. Every pixel of the grown rect is written; bits past the image's last column or row are kept.

**Rects in a list** are worked in order, each written whole before the next; where two overlap, the later's bytes stand.

**No rects** do no work and answer `[]`, under every dither.

`mux_fill()` writes exactly the rect given, not grown. It stores the color as it is into a 32-bit format (premultiplied: `(c · a + 127) / 255`), and into any other puts it over the background (step 2, as straight) and takes the NONE level or ink.

**Loops of their own.** From 32-bit premultiplied BGRA or RGBA, top down, to top-down 16-bit RGB high byte first, 18-bit RGB, 1-bit pages low bit first and 1-bit rows high bit first, under NONE and ORDERED, each pair has its own loop. They write the bytes the steps above write; the background of those targets is black, so a channel is read as stored.

# How mux_convert() converts

Between two 32-bit formats, each of any channel order, scan and alpha kind. No background is laid, nothing is reduced or dithered, and the rect does not grow. For pixel `(x, y)` of the rect, counted from its top left, whatever either scan:

1. The four bytes of the source's pixel `(rect x + x, rect y + y)` are read as `r`, `g`, `b`, `a` by the source's channel order.
2. Where the source is straight and the target premultiplied, each of `r`, `g`, `b` becomes `(c · a + 127) / 255`.
3. Where the source is premultiplied and the target straight, each becomes 0 when `a` is 0, else `(c · 255 + a / 2) / a`, capped at 255.
4. Where both have one alpha kind, all four are kept as they are.
5. They are written by the target's channel order at pixel `(x, y)` of the new image. `a` is never changed.

Its rows are packed: the stride is four bytes for each pixel of the rect's width. The memory answered is new at every call, and the source is not written.

# How mux_gd() converts

A gd pixel is an int, `0xAARRGGBB`, whose alpha is 7 bits: 0 is opaque and 127 clear. For each pixel, whatever the target's scan:

1. With `t` its 7 bits, its alpha is `a = 255 − ((t << 1) + (t >> 6))`, as libgd writes a PNG's.
2. Where the target is premultiplied, each of `r`, `g`, `b` becomes `(c · a + 127) / 255`.
3. They are written by the target's channel order.

Its rows are packed, the memory is new at every call, and the `GdImage` is not written or held.

gd's rows are read through libgd's `gd.h`; the image is asked of PHP's gd by `php_gd_libgdimageptr_from_zval_p()`, which gd exports and which is looked up when the module starts. Nothing is linked. The function is not there when the extension was built without the header, or gd is not loaded.

# Refusals

See [Refusals](/api/refusals.md): a part is `DRAW_LIST_OUT_OF_RANGE` with its name; a palette is `DRAW_LIST_BAD_LIST`, `$what` `palette`, with the ink's place (the count, for too many inks). An address of 0, a size outside 1..65535, a stride under the packed row, a rect not inside the image or empty, a point outside, a color past 32 bits and a dither of no constant are `DRAW_LIST_OUT_OF_RANGE`; a rect not four ints is `DRAW_LIST_BAD_LIST`. A format of `mux_convert()` that is not 32-bit is `DRAW_LIST_OUT_OF_RANGE`, `$what` `from` or `to`, with its layout; so is the `to` of `mux_gd()`, and a `GdImage` with a palette, `$what` `image`, with its count of colors, or with a side past 65535, `width` or `height`. An image the machine has no memory for is `DRAW_LIST_NO_MEMORY`. A format, or an image, whose constructor never ran is an `Error`.

[^stubs]: The stubs
[^core]: pixels.c
[^tables]: pixel-tables.php
