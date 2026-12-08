---
type: API
title: Refusals
description: DrawListException, its codes, and what is an Error instead.
resource: stubs/drawlist.stub.php
tags: [exceptions, constants, c]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-08T04:39:14Z }
sources:
  - id: constants
    resource: stubs/drawlist.stub.php
    title: drawlist.stub.php
  - id: exception
    resource: stubs/DrawListException.stub.php
    title: DrawListException.stub.php
---

# Exception

`DrawListException` extends `InvalidArgumentException` and adds `string $what`, the argument or call, and `float $value`, the refused number or an entry's place in its list.[^exception] A refused call changes nothing.

# Codes

| Constant | Refused | `$what` | `$value` |
|---|---|---|---|
| `DRAW_LIST_NO_START` | a segment before any `moveTo()` | the method | 0 |
| `DRAW_LIST_NOT_FINITE` | a number that is not finite | the argument; `matrix` for a product of matrices, from `box()` or `differences()` | the number |
| `DRAW_LIST_OUT_OF_RANGE` | a finite number outside what its argument takes, a glyph run's ink box with x1 under x0 or y1 under y0, an image's size under 1, a part not inside its image, or one that is none of the constants asked for; offsets that fall; two gradient points that are one; a format part a layout does not read; an address of 0, a size outside 1..65535, a stride under a row, a point outside the image, a color past 32 bits | the argument | the number |
| `DRAW_LIST_OUT_OF_RANGE` | a rect not inside its image, or empty | `rects`, `rect` | the rect's place |
| `DRAW_LIST_BAD_LIST` | a gradient's geometry or stops, or a stroke's dashes, not laid out as asked; a glyph run's ink not four numbers; an image's part not four ints; a rect not four ints | `geometry`, `stops`, `dashes`, `ink`, `part`, `rects`, `rect` | the entry's place; the count, for a part that has not four |
| `DRAW_LIST_BAD_LIST` | a palette a format cannot keep: on a layout with no inks, missing from planes, more inks than 16 or than the codes, an ink not `[int, bool, int]`, a color past `0xFFFFFF`, a code past the bits or given twice, an inverted index ink, a planar ink's code other than 0 | `palette` | the ink's place; the count, for too many inks |
| `DRAW_LIST_OUT_OF_RANGE` | a format of `mux_convert()` or `mux_gd()` that is not 32-bit | `from`, `to` | its layout |
| `DRAW_LIST_OUT_OF_RANGE` | a `GdImage` with a palette | `image` | its colors |
| `DRAW_LIST_NO_MEMORY` | an image the machine has no memory for | `size` | its bytes |
| `DRAW_LIST_UNPAIRED` | a picture from a recording whose `save()` and `restore()` do not pair | `save`, `restore` | 0 |
| `DRAW_LIST_HELD` | `attach()` of a node a group holds | `child` | 0 |
| `DRAW_LIST_UNDER_ITSELF` | `attach()` of the group itself, or one above it | `child` | 0 |

The constants are global.[^constants]

# Errors

An `Error`, not a `DrawListException`: a method on a spent `DrawRecording`; a segment added to a recorded path; a second construction of an operand, a picture or a comparison; an operand, a `MuxFormat` or a `MuxImage` whose constructor never ran; `replay()` onto an object with no public method for a call. A `TypeError`: an argument that is not the class asked for.

[^constants]: drawlist.stub.php
[^exception]: DrawListException.stub.php
