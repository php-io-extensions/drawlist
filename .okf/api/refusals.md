---
type: API
title: Refusals
description: DrawListException, its codes, and what is an Error instead.
resource: stubs/drawlist.stub.php
tags: [exceptions, constants, c]
status: draft
generated: { by: claude-sonnet/5.5, at: 2026-11-30T05:00:00Z }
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
| `DRAW_LIST_OUT_OF_RANGE` | a finite number outside what its argument takes, or one that is none of the constants asked for; offsets that fall; two gradient points that are one | the argument | the number |
| `DRAW_LIST_BAD_LIST` | a gradient's geometry or stops, or a stroke's dashes, not laid out as asked | `geometry`, `stops`, `dashes` | the entry's place |
| `DRAW_LIST_UNPAIRED` | a picture from a recording whose `save()` and `restore()` do not pair | `save`, `restore` | 0 |
| `DRAW_LIST_HELD` | `attach()` of a node a group holds | `child` | 0 |
| `DRAW_LIST_UNDER_ITSELF` | `attach()` of the group itself, or one above it | `child` | 0 |

The constants are global.[^constants]

# Errors

An `Error`, not a `DrawListException`: a method on a spent `DrawRecording`; a segment added to a recorded path; a second construction of an operand, a picture or a comparison; an operand whose constructor never ran; `replay()` onto an object with no public method for a call. A `TypeError`: an argument that is not the class asked for.

[^constants]: drawlist.stub.php
[^exception]: DrawListException.stub.php
