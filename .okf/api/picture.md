---
type: API
title: Picture
description: DrawRecording and DrawPicture - what is recorded, how it is replayed, and how a picture's box is found.
resource: stubs/DrawPicture.stub.php
tags: [picture, display-list, replay, c]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-04T19:53:53Z }
sources:
  - id: recording
    resource: stubs/DrawRecording.stub.php
    title: DrawRecording.stub.php
  - id: picture
    resource: stubs/DrawPicture.stub.php
    title: DrawPicture.stub.php
---

# Overview

A `DrawRecording` collects calls; `new DrawPicture($recording)` takes them over and never changes.[^recording][^picture] Both are final. What a picture keeps is the store's own objects.

# Recording

| Method | Keeps |
|---|---|
| `fill(path, paint, rule)` | the [kept copy](/api/path.md#the-kept-copy) of the path, the paint, the rule's constant |
| `stroke(path, paint, style)` | the kept copy, the paint, the stroke style |
| `save()`, `restore()` | the call |
| `transform(matrix)` | the matrix |
| `clip(path)` | the kept copy |
| `glyphs(run, paint)` | the run, the paint |

A path is a `DrawPath` and a run a [`DrawGlyphRun`](/api/operands.md); anything else is a `TypeError`. Paints, stroke styles, matrices and runs never change, and the objects given are kept. Nothing is built from a run: no outline and no layout.

`restore()` is recorded whatever came before it. The picture's constructor checks the pairing: no `restore()` without a `save()` open before it, and no `save()` left open. A refused recording keeps its calls. A recording a picture was made from is spent.

# Replay

`replay($reader, $nonZero, $evenOdd)` calls `$reader`'s public `fill`, `stroke`, `glyphs`, `save`, `restore`, `transform` and `clip` in recorded order, with nothing between the store and the method. `fill` gets the path, the paint and, as its third argument, `$nonZero` or `$evenOdd` for the rule recorded; without them it gets the rule's constant. The two are held only while `replay()` runs. `stroke` gets the path, paint and stroke style; `glyphs` the run and the paint; `transform` the matrix; `clip` the path. Every operand is the object the picture keeps, the same one each time. Return values are ignored; a throw ends the replay. Each method is looked up once in a replay.

With its fourth argument, `$glyphs`, false, `replay()` makes no `glyphs` call and does not look `glyphs` up: every other call is made in order, so a reader with no `glyphs` method reads the rest of the picture. It is true by default.

`holdsGlyphs()` says whether a `glyphs` call was recorded, whatever the run's ink. It is found once, when the picture is constructed.

# Box

Kept as `[x0, y0, x1, y1]` in the picture's own space, worked out the first time it is asked for, in IEEE double and in this order. A product of matrices that is not finite is refused then. A minimum or maximum keeps the first of two that do not compare as less or greater:

1. The current matrix starts as the identity, with nothing saved.
2. `save` keeps the current matrix; `restore` brings it back.
3. `transform` replaces the current matrix `M` with `M × T`: `a' = a·Ta + c·Tb`, `b' = b·Ta + d·Tb`, `c' = a·Tc + c·Td`, `d' = b·Tc + d·Td`, `e' = a·Te + c·Tf + e`, `f' = b·Te + d·Tf + f`.
4. For a fill or a stroke whose path has a box `B`, and for a run with an ink box `B`: a stroke's `B` is grown by its style's reach, `x0 − reach, y0 − reach, x1 + reach, y1 + reach`; a run's is its ink as constructed. The corners `(x0, y0)`, `(x1, y0)`, `(x1, y1)`, `(x0, y1)` go through the current matrix as `a·x + c·y + e`, `b·x + d·y + f`, and the box of the four is joined to the picture's.
5. `clip` does nothing to the box.

`box()` is null when no fill or stroke had a point and no run had ink.

[^recording]: DrawRecording.stub.php
[^picture]: DrawPicture.stub.php
