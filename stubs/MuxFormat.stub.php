<?php

/** @generate-class-entries */

/**
 * How an image's pixels are stored, made from the MUX_* constants and a palette. It never changes. A format with a
 * palette holds the table from color to ink, built when it is constructed.
 *
 * It cannot be cloned. A call that takes one refuses an object that was never constructed with an Error.
 *
 * @strict-properties
 * @not-serializable
 */
class MuxFormat
{
    /**
     * @param array $palette At most 16 inks, each [int 0xRRGGBB, bool inverted, int code]: inverted for a plane of
     *        MUX_LAYOUT_PLANAR that stores its ink as 0, code for the word an index layout stores.
     *
     * @throws DrawListException When a part is none of its constants or one the layout does not read, or the
     *         palette is not one the layout can keep.
     * @throws Error When the format was already constructed.
     */
    public function __construct(
        int $layout,
        int $bitOrder = MUX_BIT_ORDER_MSB,
        int $byteOrder = MUX_BYTE_ORDER_MSB,
        int $channelOrder = MUX_CHANNELS_RGB,
        int $scan = MUX_SCAN_TOP_DOWN,
        int $alpha = MUX_ALPHA_NONE,
        array $palette = [],
    ) {}
}
