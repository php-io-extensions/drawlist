<?php

/** @generate-class-entries */

/**
 * Memory for an image of a format and a size, zeroed, freed with the object. Rows are packed: the stride is the
 * bytes of one row (of one page row for MUX_LAYOUT_MONO_PAGES), and the planes of MUX_LAYOUT_PLANAR follow each
 * other, stride times height bytes each.
 *
 * The memory is the machine's: PHP's memory limit does not count it. It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
class MuxImage
{
    /**
     * @throws DrawListException When the width or the height is outside 1 to 65535, or there is no memory for it.
     * @throws Error When the format was never constructed, or the image was already constructed.
     */
    public function __construct(MuxFormat $format, int $width, int $height) {}

    /** Where the memory starts. */
    public function address(): int {}

    /** Bytes from one row to the next. */
    public function stride(): int {}

    /** Bytes of the whole image. */
    public function size(): int {}
}
