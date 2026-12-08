---
okf_version: "0.2"
---

# ext-drawlist

* [Path](api/path.md) - DrawPath: building and reading a path, its layout in memory, and the copy a recording keeps.
* [Operands](api/operands.md) - DrawMatrix, DrawStrokeStyle, DrawSolidPaint, DrawGradientPaint, DrawGlyphRun, DrawImage and the DRAW_* constants.
* [Picture](api/picture.md) - DrawRecording and DrawPicture: what is recorded, how it is replayed, and how a picture's box is found.
* [Group](api/group.md) - DrawGroup and DrawComparison: the tree, the revision, the values a group holds, and how two states of a tree are compared.
* [Muxing](api/muxing.md) - MuxFormat, MuxImage, mux_rects(), mux_convert(), mux_gd(), mux_pixel(), mux_fill(), the fixed tables, and every step of a conversion.
* [Refusals](api/refusals.md) - DrawListException, its codes, and what is an Error instead.

# Runbooks

* [Build, install, test](runbooks/build.md) - Scratch build with gen_stub, the two installers, Pest.
