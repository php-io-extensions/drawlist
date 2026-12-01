<?php

/** @generate-class-entries */

/**
 * A 2D affine matrix, six numbers: x' = a·x + c·y + e, y' = b·x + d·y + f. It never changes.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with
 * an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawMatrix
{
    /**
     * @throws DrawListException When a number is not finite.
     * @throws Error When the matrix was already constructed.
     */
    public function __construct(float $a, float $b, float $c, float $d, float $e, float $f) {}

    /** @return array{float, float, float, float, float, float} a, b, c, d, e, f */
    public function toArray(): array {}
}
