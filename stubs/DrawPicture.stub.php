<?php

/** @generate-class-entries */

/**
 * A recorded picture: the calls of one DrawRecording, in order. It never changes.
 *
 * It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
final class DrawPicture
{
    /**
     * Takes the recording's calls over. The recording is spent. A recording refused here keeps
     * its calls and is not spent.
     *
     * @throws DrawListException When the recording's save() and restore() calls do not pair: a
     *                           restore() with no save() open before it, or a save() left open.
     * @throws Error When the recording is spent, or the picture was already constructed.
     */
    public function __construct(DrawRecording $recording) {}

    /**
     * Call $reader once for each recorded call, in order:
     *
     *     fill(DrawPath $path, DrawSolidPaint|DrawGradientPaint $paint, mixed $rule)
     *     stroke(DrawPath $path, DrawSolidPaint|DrawGradientPaint $paint, DrawStrokeStyle $style)
     *     glyphs(DrawGlyphRun $run, DrawSolidPaint|DrawGradientPaint $paint)
     *     save()
     *     restore()
     *     transform(DrawMatrix $matrix)
     *     clip(DrawPath $path)
     *
     * Every operand is the object the picture keeps, the same one on every replay. $nonZero and
     * $evenOdd are a value for each fill rule: fill() is given the one for the rule the call was
     * recorded with, as its third argument. Neither is kept after replay() returns. What a method
     * returns is ignored; what it throws ends the replay.
     *
     * With $glyphs false, no glyphs call is made and glyphs() is not looked up: every other call
     * is made in order.
     *
     * @param mixed $nonZero The value for DRAW_FILL_NON_ZERO.
     * @param mixed $evenOdd The value for DRAW_FILL_EVEN_ODD.
     * @param bool $glyphs Whether glyphs calls are made.
     *
     * @throws Error When $reader has no public method for a call it is to be given.
     */
    public function replay(object $reader, mixed $nonZero = DRAW_FILL_NON_ZERO, mixed $evenOdd = DRAW_FILL_EVEN_ODD, bool $glyphs = true): void {}

    /** Whether a glyphs call was recorded. */
    public function holdsGlyphs(): bool {}

    /**
     * The box of everything the picture draws, in its own space, [x0, y0, x1, y1]; null when no
     * fill or stroke has a point and no glyph run has ink. For each fill and stroke: the path's
     * box, grown by the style's reach for a stroke; for each glyph run, its ink. That box's four
     * corners are put through the matrices recorded before it, with save() and restore() keeping
     * them. Clips are ignored. Worked out on the first call and kept.
     *
     * @throws DrawListException When a product of the recorded matrices is not finite.
     */
    public function box(): ?array {}

    /** The group that holds the picture, the same object; null when none does. */
    public function holder(): ?DrawGroup {}
}
