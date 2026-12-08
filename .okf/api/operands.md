---
type: API
title: Operands
description: DrawMatrix, DrawStrokeStyle, DrawSolidPaint, DrawGradientPaint, DrawGlyphRun, DrawImage and the DRAW_* constants.
resource: stubs/
tags: [matrix, stroke, paint, gradient, constants, c]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-08T01:07:04Z }
sources:
  - id: stubs
    resource: stubs/
    title: DrawMatrix, DrawStrokeStyle, DrawSolidPaint, DrawGradientPaint, DrawGlyphRun, DrawImage and drawlist stubs
---

# Overview

Six classes that never change, constructed once. They can be extended; a call that takes one refuses an object whose constructor never ran with an `Error`.[^stubs]

| Class | Constructor | Takes | Reads back |
|---|---|---|---|
| `DrawMatrix` | `(a, b, c, d, e, f)` | finite numbers | `toArray()` |
| `DrawStrokeStyle` | `(width, cap, join, miterLimit, dashes, dashOffset, reach)` | width, each dash and reach 0 or more; miterLimit 1 or more; all finite | `width()`, `capCode()`, `joinCode()`, `miterLimit()`, `dashes()`, `dashOffset()`, `reach()` |
| `DrawSolidPaint` | `(red, green, blue, alpha)` | each 0..1 | `components()` |
| `DrawGradientPaint` | `(kind, geometry, stops, spread)` | linear: x0, y0, x1, y1, the points differing; radial: cx, cy, radius above 0; at least one stop `[offset, red, green, blue, alpha]`, each 0..1, offsets not falling | `kind()` (`'linear'` or `'radial'`), `geometry()`, `stops()`, `spreadCode()` |
| `DrawGlyphRun` | `(ink)` | `[x0, y0, x1, y1]`, finite, x1 not under x0 and y1 not under y0; or null for a run with no ink | `ink()` |
| `DrawImage` | `(width, height)` | ints, 1 or more | `size()` |

The reach of a stroke style is the caller's: how far past a path's box the stroke may write, which a picture's box grows by.

A `DrawGlyphRun` is a run of glyphs as a recording keeps it: the box around its ink, in the space it is drawn in, which a picture's box takes in as it takes a path's. The store builds nothing from it.

A `DrawImage` is an image as a recording keeps it: its size in pixels, drawn one unit to a pixel from the origin. The store holds no pixel of it.

# Constants

| Constants | Values |
|---|---|
| `DRAW_FILL_NON_ZERO`, `DRAW_FILL_EVEN_ODD` | 0, 1 |
| `DRAW_CAP_BUTT`, `DRAW_CAP_ROUND`, `DRAW_CAP_SQUARE` | 0, 1, 2 |
| `DRAW_JOIN_MITER`, `DRAW_JOIN_ROUND`, `DRAW_JOIN_BEVEL` | 0, 1, 2 |
| `DRAW_SPREAD_PAD`, `DRAW_SPREAD_REPEAT`, `DRAW_SPREAD_REFLECT` | 0, 1, 2 |
| `DRAW_GRADIENT_LINEAR`, `DRAW_GRADIENT_RADIAL` | 0, 1 |
| `DRAW_SAMPLING_SMOOTH`, `DRAW_SAMPLING_NEAREST` | 0, 1 |

[^stubs]: The stubs
