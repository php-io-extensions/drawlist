---
type: API
title: Operands
description: DrawMatrix, DrawStrokeStyle, DrawSolidPaint, DrawGradientPaint and the DRAW_* constants.
resource: stubs/
tags: [matrix, stroke, paint, gradient, constants, c]
status: draft
generated: { by: claude-sonnet/5.5, at: 2026-11-30T03:00:00Z }
sources:
  - id: stubs
    resource: stubs/
    title: DrawMatrix, DrawStrokeStyle, DrawSolidPaint, DrawGradientPaint and drawlist stubs
---

# Overview

Four classes that never change, constructed once. They can be extended; a call that takes one refuses an object whose constructor never ran with an `Error`.[^stubs]

| Class | Constructor | Takes | Reads back |
|---|---|---|---|
| `DrawMatrix` | `(a, b, c, d, e, f)` | finite numbers | `toArray()` |
| `DrawStrokeStyle` | `(width, cap, join, miterLimit, dashes, dashOffset, reach)` | width, each dash and reach 0 or more; miterLimit 1 or more; all finite | `width()`, `capCode()`, `joinCode()`, `miterLimit()`, `dashes()`, `dashOffset()`, `reach()` |
| `DrawSolidPaint` | `(red, green, blue, alpha)` | each 0..1 | `components()` |
| `DrawGradientPaint` | `(kind, geometry, stops, spread)` | linear: x0, y0, x1, y1, the points differing; radial: cx, cy, radius above 0; at least one stop `[offset, red, green, blue, alpha]`, each 0..1, offsets not falling | `kind()` (`'linear'` or `'radial'`), `geometry()`, `stops()`, `spreadCode()` |

The reach of a stroke style is the caller's: how far past a path's box the stroke may write, which a picture's box grows by.

# Constants

| Constants | Values |
|---|---|
| `DRAW_FILL_NON_ZERO`, `DRAW_FILL_EVEN_ODD` | 0, 1 |
| `DRAW_CAP_BUTT`, `DRAW_CAP_ROUND`, `DRAW_CAP_SQUARE` | 0, 1, 2 |
| `DRAW_JOIN_MITER`, `DRAW_JOIN_ROUND`, `DRAW_JOIN_BEVEL` | 0, 1, 2 |
| `DRAW_SPREAD_PAD`, `DRAW_SPREAD_REPEAT`, `DRAW_SPREAD_REFLECT` | 0, 1, 2 |
| `DRAW_GRADIENT_LINEAR`, `DRAW_GRADIENT_RADIAL` | 0, 1 |

[^stubs]: The stubs
