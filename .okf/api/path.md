---
type: API
title: Path
description: DrawPath - building and reading a path, its layout in memory, and the copy a recording keeps.
resource: stubs/DrawPath.stub.php
tags: [path, packing, c]
status: draft
generated: { by: claude-sonnet/5.5, at: 2026-12-03T07:56:38Z }
sources:
  - id: stub
    resource: stubs/DrawPath.stub.php
    title: DrawPath.stub.php
  - id: source
    resource: src/DrawPath.c
    title: DrawPath.c
---

# Overview

A path built in the store's memory.[^stub] The class can be extended.

# Building

| Method | Adds |
|---|---|
| `moveTo(x, y)` | `M`; it starts a subpath |
| `lineTo(x, y)` | `L` |
| `quadTo(cx, cy, x, y)` | `Q` |
| `cubicTo(c1x, c1y, c2x, c2y, x, y)` | `C` |
| `close()` | `Z`, when a subpath is open; nothing otherwise |

Every number is checked first, in the order of the arguments: one that is not finite is refused with the message `A path takes finite numbers.` Then, for `lineTo()`, `quadTo()` and `cubicTo()`, a path with no `moveTo()` yet is refused with `A path starts with moveTo().` After a `close()`, the next such segment first adds `M` at the closed subpath's start. Each call returns the path.[^source]

A new path is empty: the class has no constructor, and segments are added one call at a time.

# Reading

`ops()` gives `['M', x, y]` and the rest, every number a float. `bounds()` gives `[x0, y0, x1, y1]` of every point and control point, or null.

`rect()` gives `[min x, min y, max x, max y]` when the path is one closed axis-aligned rectangle, else null. Such a path is `M`, three or four `L`, and an optional `Z`, nothing more. A fourth `L` ends at the `M`'s point. The four edges, the last one back to the start, are alternately level (the same y) and upright (the same x), in either winding, and each has a length. Corners are compared as the numbers are, with no tolerance, so `-0.0` and `0.0` are one.[^source]

# Layout

A path is two blocks of memory. The kinds: one byte for each segment, `M` 77, `L` 76, `Q` 81, `C` 67, `Z` 90. The numbers: the segments' numbers in the same order, 64-bit floats in the machine's byte order.

| Kind | Numbers |
|---|---|
| `M` | x, y |
| `L` | x, y |
| `Q` | cx, cy, x, y |
| `C` | c1x, c1y, c2x, c2y, x, y |
| `Z` | none |

`kindsAddress()` and `kindCount()`, `numbersAddress()` and `numberCount()` give each block as an integer address and a count; an address is 0 when its count is. A recorded copy's blocks do not change or move while the copy lives; `recorded()` is true for one. A path still being built may move them when a segment is added, so an address it gave holds until then. Up to 8 kinds and 6 numbers are held in the object itself.

# The kept copy

A recording and a group's clip keep a copy of a path as it is: a new object of the same class, made without its constructor, with the values the path's declared properties had when the copy was made (the value of a property that is a reference, not the reference; dynamic properties are not copied). It does not change: `moveTo()`, `lineTo()`, `quadTo()`, `cubicTo()` or `close()` on it calls its protected `refuseChange()`, before the numbers are looked at, which throws an `Error`, `A recorded path does not change.` A subclass may override it to throw its own exception; when the override returns, the `Error` is thrown. The copy is unchanged either way. A path gives the same copy until a segment is added to it, and a copy is its own copy.

[^stub]: DrawPath.stub.php
[^source]: DrawPath.c
