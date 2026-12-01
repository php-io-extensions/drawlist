<?php

/** @generate-class-entries */

/**
 * One color: red, green, blue and alpha, each 0 to 1. It never changes.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with
 * an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawSolidPaint
{
    /**
     * @throws DrawListException When a number is not finite or is outside 0..1.
     * @throws Error When the paint was already constructed.
     */
    public function __construct(float $red, float $green, float $blue, float $alpha) {}

    /** @return array{float, float, float, float} red, green, blue, alpha */
    public function components(): array {}
}
