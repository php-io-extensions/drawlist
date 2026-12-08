<?php

declare(strict_types=1);

/*
| mux_convert(): 32-bit pixels in another 32-bit format, whole or a part, the alpha kept. mux_pixel() reads a
| premultiplied pixel back straight, so a pixel's bytes are read in the straight format of the same channel order.
*/

/** A format of this order and alpha. */
function four(int $channels, int $alpha, int $scan = MUX_SCAN_TOP_DOWN): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_RGBA8888, channelOrder: $channels, scan: $scan, alpha: $alpha);
}

/** A 1 by 1 image whose bytes read red, green, blue, alpha as $stored in its order, whatever its alpha kind. */
function stored(int $channels, int $stored): MuxImage
{
    $image = new MuxImage(four($channels, MUX_ALPHA_STRAIGHT), 1, 1);
    mux_fill(four($channels, MUX_ALPHA_STRAIGHT), $image->address(), 4, 1, 1, [0, 0, 1, 1], $stored);

    return $image;
}

/** The bytes of one pixel as stored, red, green, blue, alpha. */
function bytesAt(MuxImage $image, int $channels, int $x = 0, int $y = 0, int $width = 1, int $height = 1): int
{
    return mux_pixel(four($channels, MUX_ALPHA_STRAIGHT), $image->address(), $image->stride(), $width, $height, $x, $y);
}

dataset('orders', [
    'RGBA' => [MUX_CHANNELS_RGBA],
    'BGRA' => [MUX_CHANNELS_BGRA],
    'ARGB' => [MUX_CHANNELS_ARGB],
    'ABGR' => [MUX_CHANNELS_ABGR],
]);

/*
| straight 200, 100, 50 at alpha 128: (200 * 128 + 127) / 255 = 100, (100 * 128 + 127) / 255 = 50,
| (50 * 128 + 127) / 255 = 25. Back: (100 * 255 + 64) / 128 = 199, (50 * 255 + 64) / 128 = 100,
| (25 * 255 + 64) / 128 = 50. A color over its alpha, 200 at 128: (200 * 255 + 64) / 128 = 398, capped at 255.
*/
dataset('steps', [
    'multiplied' => [MUX_ALPHA_STRAIGHT, MUX_ALPHA_PREMULTIPLIED, 0xC8643280, 0x64321980],
    'divided' => [MUX_ALPHA_PREMULTIPLIED, MUX_ALPHA_STRAIGHT, 0x64321980, 0xC7643280],
    'multiplied, clear' => [MUX_ALPHA_STRAIGHT, MUX_ALPHA_PREMULTIPLIED, 0xC8643200, 0x00000000],
    'divided, clear' => [MUX_ALPHA_PREMULTIPLIED, MUX_ALPHA_STRAIGHT, 0xC8643200, 0x00000000],
    'multiplied, opaque' => [MUX_ALPHA_STRAIGHT, MUX_ALPHA_PREMULTIPLIED, 0xC86432FF, 0xC86432FF],
    'divided, opaque' => [MUX_ALPHA_PREMULTIPLIED, MUX_ALPHA_STRAIGHT, 0xC86432FF, 0xC86432FF],
    'divided, a color over its alpha' => [MUX_ALPHA_PREMULTIPLIED, MUX_ALPHA_STRAIGHT, 0xC8321980, 0xFF643280],
    'straight to straight' => [MUX_ALPHA_STRAIGHT, MUX_ALPHA_STRAIGHT, 0xC8643200, 0xC8643200],
    'premultiplied to premultiplied' => [MUX_ALPHA_PREMULTIPLIED, MUX_ALPHA_PREMULTIPLIED, 0xC8643280, 0xC8643280],
]);

it('keeps the alpha and puts every channel in its place', function (int $fromAlpha, int $toAlpha, int $given, int $expected, int $from) {
    foreach ([MUX_CHANNELS_RGBA, MUX_CHANNELS_BGRA, MUX_CHANNELS_ARGB, MUX_CHANNELS_ABGR] as $to) {
        $source = stored($from, $given);
        $made = mux_convert(four($from, $fromAlpha), $source->address(), 4, 1, 1, [0, 0, 1, 1], four($to, $toAlpha));

        expect(dechex(bytesAt($made, $to)))->toBe(dechex($expected));
        expect(bytesAt($source, $from))->toBe($given);
    }
})->with('steps')->with('orders');

it('cuts a part out of padded rows into packed ones', function (int $to) {
    $format = four(MUX_CHANNELS_RGBA, MUX_ALPHA_STRAIGHT);
    $wide = new MuxImage($format, 8, 4);
    for ($y = 0; $y < 4; $y++) {
        for ($x = 0; $x < 8; $x++) {
            mux_fill($format, $wide->address(), 32, 8, 4, [$x, $y, 1, 1], ($x << 24) | ($y << 16) | 0xFF);
        }
    }

    // The image is the first five columns of the memory; the part starts at its column 2, row 1.
    $part = mux_convert($format, $wide->address(), 32, 5, 4, [2, 1, 3, 2], four($to, MUX_ALPHA_STRAIGHT));

    expect([$part->stride(), $part->size()])->toBe([12, 24]);
    for ($y = 0; $y < 2; $y++) {
        for ($x = 0; $x < 3; $x++) {
            expect(bytesAt($part, $to, $x, $y, 3, 2))->toBe((($x + 2) << 24) | (($y + 1) << 16) | 0xFF);
        }
    }
})->with(['the same format' => [MUX_CHANNELS_RGBA], 'another' => [MUX_CHANNELS_BGRA]]);

it('reads and writes the scan of each format', function (int $fromScan, int $toScan) {
    $from = four(MUX_CHANNELS_RGBA, MUX_ALPHA_STRAIGHT, $fromScan);
    $to = four(MUX_CHANNELS_RGBA, MUX_ALPHA_STRAIGHT, $toScan);
    $image = new MuxImage($from, 1, 3);
    foreach ([0x010000FF, 0x020000FF, 0x030000FF] as $y => $color) {
        mux_fill($from, $image->address(), 4, 1, 3, [0, $y, 1, 1], $color);
    }

    $part = mux_convert($from, $image->address(), 4, 1, 3, [0, 1, 1, 2], $to);

    expect(mux_pixel($to, $part->address(), 4, 1, 2, 0, 0))->toBe(0x020000FF)
        ->and(mux_pixel($to, $part->address(), 4, 1, 2, 0, 1))->toBe(0x030000FF);
})->with([[MUX_SCAN_TOP_DOWN], [MUX_SCAN_BOTTOM_UP]])->with([[MUX_SCAN_TOP_DOWN], [MUX_SCAN_BOTTOM_UP]]);

it('answers memory of its own each time', function () {
    $source = stored(MUX_CHANNELS_RGBA, 0x112233FF);
    $convert = fn () => mux_convert(rgba(), $source->address(), 4, 1, 1, [0, 0, 1, 1], rgba());
    [$a, $b] = [$convert(), $convert()];
    mux_fill(rgba(), $source->address(), 4, 1, 1, [0, 0, 1, 1], 0);

    expect($a->address())->not->toBe($b->address())->not->toBe($source->address())
        ->and(bytesAt($a, MUX_CHANNELS_RGBA))->toBe(0x112233FF);
});

it('refuses what it cannot convert', function (array $change, array $refused) {
    $source = new MuxImage(rgba(), 4, 4);
    $arguments = [...['from' => rgba(), 'address' => $source->address(), 'stride' => 16, 'width' => 4, 'height' => 4, 'rect' => [0, 0, 4, 4], 'to' => rgba()], ...$change];

    expect(refusal(fn () => mux_convert(...$arguments)))->toBe($refused);
})->with([
    'a source not 32-bit' => fn () => [['from' => new MuxFormat(MUX_LAYOUT_RGB888)], [DRAW_LIST_OUT_OF_RANGE, 'from', (float) MUX_LAYOUT_RGB888]],
    'a target not 32-bit' => fn () => [['to' => new MuxFormat(MUX_LAYOUT_RGB565)], [DRAW_LIST_OUT_OF_RANGE, 'to', (float) MUX_LAYOUT_RGB565]],
    'an address of 0' => [['address' => 0], [DRAW_LIST_OUT_OF_RANGE, 'address', 0.0]],
    'a stride under a row' => [['stride' => 15], [DRAW_LIST_OUT_OF_RANGE, 'stride', 15.0]],
    'no width' => [['width' => 0], [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
    'too high' => [['height' => 65536], [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
    'an empty rect' => [['rect' => [0, 0, 0, 4]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
    'a rect outside' => [['rect' => [1, 0, 4, 4]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
    'a rect of three' => [['rect' => [0, 0, 4]], [DRAW_LIST_BAD_LIST, 'rect', 0.0]],
]);

it('is an Error with a format that was never constructed', function () {
    $empty = (new ReflectionClass(MuxFormat::class))->newInstanceWithoutConstructor();

    expect(fn () => mux_convert(rgba(), 1, 4, 1, 1, [0, 0, 1, 1], $empty))->toThrow(Error::class, 'never constructed');
});

it('refuses an image the machine has no memory for, and can be constructed after', function () {
    [$soft, $hard] = [posix_getrlimit(POSIX_RLIMIT_AS)[0], posix_getrlimit(POSIX_RLIMIT_AS)[1]];
    $limit = fn ($n) => $n === 'unlimited' ? POSIX_RLIMIT_INFINITY : $n;
    $image = (new ReflectionClass(MuxImage::class))->newInstanceWithoutConstructor();
    posix_setrlimit(POSIX_RLIMIT_AS, 8 << 30, $limit($hard));
    try {
        $refused = refusal(fn () => $image->__construct(rgba(), 65535, 65535));
    } finally {
        posix_setrlimit(POSIX_RLIMIT_AS, $limit($soft), $limit($hard));
    }

    expect($refused)->toBe([DRAW_LIST_NO_MEMORY, 'size', 65535.0 * 65535 * 4]);
    $image->__construct(rgba(), 2, 2);
    expect($image->size())->toBe(16);
})->skip(PHP_OS_FAMILY !== 'Linux' || ! function_exists('posix_setrlimit'), 'only Linux holds a process to an address space limit');

it('is not counted against the memory limit', function () {
    $before = memory_get_usage();
    $image = new MuxImage(rgba(), 4096, 4096);

    expect(memory_get_usage() - $before)->toBeLessThan(1 << 20)->and($image->size())->toBe(67108864);
});
