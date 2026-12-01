<?php

/** @generate-class-entries */

/**
 * Colors that change with the position: linear, along the line from (x0, y0) to (x1, y1), or
 * radial, with the distance from (cx, cy) out to a radius. It never changes.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with
 * an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawGradientPaint
{
    /**
     * @param int $kind DRAW_GRADIENT_LINEAR or DRAW_GRADIENT_RADIAL.
     * @param array $geometry Linear: x0, y0, x1, y1, the two points differing. Radial: cx, cy,
     *                        radius, the radius above 0.
     * @param array $stops A list of stops, at least one, each [offset, red, green, blue, alpha]:
     *                     the offsets 0..1 and not falling, each component 0..1.
     * @param int $spread DRAW_SPREAD_PAD, DRAW_SPREAD_REPEAT or DRAW_SPREAD_REFLECT.
     *
     * @throws DrawListException When the geometry or a stop is not laid out so, or a number is
     *                           not finite or outside what it takes.
     * @throws Error When the paint was already constructed.
     */
    public function __construct(int $kind, array $geometry, array $stops, int $spread) {}

    /** 'linear' or 'radial'. */
    public function kind(): string {}

    /** @return list<float> linear: x0, y0, x1, y1; radial: cx, cy, radius */
    public function geometry(): array {}

    /** @return list<array{float, float, float, float, float}> offset, red, green, blue, alpha */
    public function stops(): array {}

    /** The DRAW_SPREAD_* constant it was made with. */
    public function spreadCode(): int {}
}
