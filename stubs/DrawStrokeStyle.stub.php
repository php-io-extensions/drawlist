<?php

/** @generate-class-entries */

/**
 * How a path is stroked: a width, a cap, a join, a miter limit, a dash pattern with its offset,
 * and how far past a path's box the stroke may write. It never changes.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with
 * an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawStrokeStyle
{
    /**
     * @param float $width 0 or more.
     * @param int $cap DRAW_CAP_BUTT, DRAW_CAP_ROUND or DRAW_CAP_SQUARE.
     * @param int $join DRAW_JOIN_MITER, DRAW_JOIN_ROUND or DRAW_JOIN_BEVEL.
     * @param float $miterLimit 1 or more.
     * @param array $dashes Dash and gap lengths in turn, each 0 or more; none for a solid line.
     * @param float $reach 0 or more: what a picture's box grows the path's box by on every side,
     *                     in the path's own space. The caller works it out.
     *
     * @throws DrawListException When a number is not finite or outside what it takes, or a dash
     *                           is not a number.
     * @throws Error When the style was already constructed.
     */
    public function __construct(float $width, int $cap, int $join, float $miterLimit, array $dashes, float $dashOffset, float $reach) {}

    public function width(): float {}

    /** The DRAW_CAP_* constant it was made with. */
    public function capCode(): int {}

    /** The DRAW_JOIN_* constant it was made with. */
    public function joinCode(): int {}

    public function miterLimit(): float {}

    /** @return list<float> */
    public function dashes(): array {}

    public function dashOffset(): float {}

    public function reach(): float {}
}
