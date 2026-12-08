---
type: API
title: Group
description: DrawGroup and DrawComparison - the tree, the revision, the values a group holds, and how two states of a tree are compared.
resource: stubs/DrawGroup.stub.php
tags: [group, tree, damage, matrix, c]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-08T01:07:04Z }
sources:
  - id: stub
    resource: stubs/DrawGroup.stub.php
    title: DrawGroup.stub.php
  - id: comparison
    resource: stubs/DrawComparison.stub.php
    title: DrawComparison.stub.php
---

# Overview

A group holds pictures and groups in paint order, with a matrix, a clip and an alpha that apply to all of them.[^stub] Both classes here are final. Every method that returns a node returns the same object that was given.

# Tree

| Method | What it does |
|---|---|
| `attach(child)` | Puts a node last. Refused when a group holds it, or when it is this group or one this group is under |
| `detach(child)` | Takes a node out; false when this group does not hold it |
| `children()` | The children in paint order |
| `holder()` | The group that holds this one; `DrawPicture::holder()` is the same for a picture |
| `holdsGlyphs()` | Whether a picture under the group, at any depth, recorded a `glyphs` call; walked each time it is asked |
| `holdsImages()` | The same, for an `image` call |

A group keeps its children alive. A child keeps no reference to its group, and has no holder once the group is gone.

# State and revision

| Value | Set and read | Same as held when |
|---|---|---|
| Matrix: a `DrawMatrix`, or none | `setMatrix()`, `matrix()` | the six numbers are equal, or both are none |
| Clip: a path, kept as it is when set, or none | `setClipPath()`, `clipPath()` | the same counts and the same bytes in both blocks (-0.0 is not 0.0), or both are none |
| Opacity, 0.0 to 1.0, 1.0 to start | `setOpacity()`, `opacity()` | the number is equal |

A new group's revision is 1. It rises by 1, in the group and in every group above it, on `attach()`, on a `detach()` that took something out, and on a set that changed a value. Setting what is already held changes nothing and keeps what is held.

# Comparison

A `DrawComparison` is made of one group, which it keeps alive.[^comparison] Its `differences()` answers where the tree under that group differs from its own last call; two comparisons of one tree each keep their own. Rects are `[x, y, width, height]` in the group's own space with its matrix applied.

1. Walk the tree in paint order from the group, with the identity matrix, an opacity of 1.0 and no clips. Entering a group: when it has a matrix, the current one becomes `current × group's` (the [picture](/api/picture.md) product); the opacity is multiplied by the group's; when it has a clip, the clip's segments and the current matrix are added to the chain.
2. Each picture is an entry: the picture, the matrix, the opacity, the chain of clips, and its box through the matrix (the four corners, as for a picture's box), a run of glyphs counting by its ink and an image by its size or its part's, or none when the picture draws nothing.
3. A picture was there before when the same object was in the last walk. Of those, one longest run that kept its order stays in place (a longest increasing run of their old positions, by patience sorting).
4. In the new order: an entry in that run, equal to its old one in every part, reports nothing. Any other entry that was there before reports its old box, then its new box when that differs from the old. A new entry reports its box.
5. Then, in the old order, each entry that is gone reports its box.

An entry with no box reports nothing. The walk is kept, the pictures held with it, until the next call. A product of matrices that is not finite, a group's or a picture's own, is refused, and the last walk stays.

[^stub]: DrawGroup.stub.php
[^comparison]: DrawComparison.stub.php
