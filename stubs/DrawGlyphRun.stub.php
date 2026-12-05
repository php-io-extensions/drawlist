<?php

/** @generate-class-entries */

/**
 * A run of glyphs as a recording keeps it: the box around its ink, in the space it is drawn in, or none when no
 * glyph of the run has ink. It never changes. The store builds nothing from it: no outline and no layout.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawGlyphRun
{
    /**
     * @param array|null $ink [x0, y0, x1, y1]; null when no glyph has ink.
     *
     * @throws DrawListException When $ink is not a list of four numbers, a number is not finite, or x1 is under x0
     *                           or y1 under y0.
     * @throws Error When the run was already constructed.
     */
    public function __construct(?array $ink) {}

    /** @return array{float, float, float, float}|null x0, y0, x1, y1, as constructed. */
    public function ink(): ?array {}
}
