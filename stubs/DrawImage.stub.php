<?php

/** @generate-class-entries */

/**
 * An image as a recording keeps it: its size in pixels, drawn one unit to a pixel with its top-left at the origin.
 * It never changes. The store holds no pixel of it and reads none.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawImage
{
    /**
     * @throws DrawListException When the width or the height is under 1.
     * @throws Error When the image was already constructed.
     */
    public function __construct(int $width, int $height) {}

    /** @return array{int, int} The width and the height, as constructed. */
    public function size(): array {}
}
