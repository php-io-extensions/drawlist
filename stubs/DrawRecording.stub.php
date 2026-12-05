<?php

/** @generate-class-entries */

/**
 * The calls of a picture, while they are being recorded. Each is kept in order with its
 * operands: the store's own paths, paints, stroke styles, matrices and glyph runs, and a fill rule
 * as one of its constants. Nothing is drawn, flattened or put through a matrix.
 *
 * A DrawPath is kept as it is when recorded (see DrawPath). The other operands never change, and
 * are kept as the objects given.
 *
 * `new DrawPicture($recording)` takes the calls over. The recording is spent then: every
 * method on it is an Error. It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
final class DrawRecording
{
    /**
     * @param int $rule DRAW_FILL_NON_ZERO or DRAW_FILL_EVEN_ODD.
     *
     * @throws DrawListException When the rule is neither constant.
     * @throws Error When the recording is spent.
     */
    public function fill(DrawPath $path, DrawSolidPaint|DrawGradientPaint $paint, int $rule): void {}

    /** @throws Error When the recording is spent. */
    public function stroke(DrawPath $path, DrawSolidPaint|DrawGradientPaint $paint, DrawStrokeStyle $style): void {}

    /**
     * A run of glyphs, painted. The run is kept as the object given, as a paint is.
     *
     * @throws Error When the recording is spent.
     */
    public function glyphs(DrawGlyphRun $run, DrawSolidPaint|DrawGradientPaint $paint): void {}

    /** @throws Error When the recording is spent. */
    public function save(): void {}

    /**
     * Recorded as it comes. Whether it pairs with a save() is checked when the picture is made.
     *
     * @throws Error When the recording is spent.
     */
    public function restore(): void {}

    /**
     * From here on, paths go through the current matrix times this one: the point goes through
     * this one first.
     *
     * @throws Error When the recording is spent.
     */
    public function transform(DrawMatrix $matrix): void {}

    /**
     * A clip does not narrow the picture's box.
     *
     * @throws Error When the recording is spent.
     */
    public function clip(DrawPath $path): void {}
}
