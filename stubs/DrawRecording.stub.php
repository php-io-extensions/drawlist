<?php

/** @generate-class-entries */

/**
 * The calls of a picture, while they are being recorded. Each is kept in order with its
 * operands: the store's own paths, paints, stroke styles, matrices, glyph runs and images, and a fill
 * rule and a sampling as one of its constants. Nothing is drawn, flattened or put through a matrix.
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

    /**
     * An image, its top-left pixel at the origin, one unit to a pixel. The image is kept as the object given.
     *
     * @param int|null $sampling DRAW_SAMPLING_SMOOTH or DRAW_SAMPLING_NEAREST; null when neither is asked for.
     * @param array|null $part [x, y, width, height], ints, the pixels of the image that are drawn, their top-left at
     *                         the origin; null for the whole image.
     *
     * @throws DrawListException When the opacity is not finite or is outside 0..1, the sampling is neither constant,
     *                           or the part is not four ints or not a rect inside the image. Nothing is recorded.
     * @throws Error When the recording is spent.
     */
    public function image(DrawImage $image, float $opacity = 1.0, ?int $sampling = null, ?array $part = null): void {}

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
