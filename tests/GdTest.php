<?php

declare(strict_types=1);

/*
| mux_gd(): a GdImage's pixels in a 32-bit format. gd keeps alpha in 7 bits, 0 opaque and 127 clear; t of them is
| 255 - ((t << 1) + (t >> 6)) in 8. With gd loaded, an extension built without libgd's header fails here.
*/

/** A truecolor image whose every pixel is put as it is. */
function truecolor(int $width = 1, int $height = 1): GdImage
{
    $image = imagecreatetruecolor($width, $height);
    imagealphablending($image, false);

    return $image;
}

describe('mux_gd()', function () {
    /*
    | 200, 100, 50 at t 64: a = 255 - (128 + 1) = 126, and multiplied (200 * 126 + 127) / 255 = 99, (100 * 126 + 127) / 255
    | = 49, (50 * 126 + 127) / 255 = 25. At t 63: a = 255 - 126 = 129, and 101, 51, 25. At t 1: a = 253.
    */
    it('widens the alpha and puts every channel in its place', function (int $t, int $alpha, int $expected) {
        $gd = truecolor();
        imagesetpixel($gd, 0, 0, ($t << 24) | 0xC86432);

        foreach ([MUX_CHANNELS_RGBA, MUX_CHANNELS_BGRA, MUX_CHANNELS_ARGB, MUX_CHANNELS_ABGR] as $channels) {
            expect(dechex(bytesAt(mux_gd($gd, four($channels, $alpha)), $channels)))->toBe(dechex($expected));
        }
        expect(imagecolorat($gd, 0, 0))->toBe(($t << 24) | 0xC86432);
    })->with([
        'opaque, straight' => [0, MUX_ALPHA_STRAIGHT, 0xC86432FF],
        'opaque, multiplied' => [0, MUX_ALPHA_PREMULTIPLIED, 0xC86432FF],
        'nearly opaque, straight' => [1, MUX_ALPHA_STRAIGHT, 0xC86432FD],
        'over half, straight' => [63, MUX_ALPHA_STRAIGHT, 0xC8643281],
        'over half, multiplied' => [63, MUX_ALPHA_PREMULTIPLIED, 0x65331981],
        'under half, straight' => [64, MUX_ALPHA_STRAIGHT, 0xC864327E],
        'under half, multiplied' => [64, MUX_ALPHA_PREMULTIPLIED, 0x6331197E],
        'clear, straight' => [127, MUX_ALPHA_STRAIGHT, 0xC8643200],
        'clear, multiplied' => [127, MUX_ALPHA_PREMULTIPLIED, 0x00000000],
    ]);

    it('puts every pixel in its place, in packed rows', function (int $scan) {
        $gd = truecolor(3, 2);
        $format = four(MUX_CHANNELS_BGRA, MUX_ALPHA_STRAIGHT, $scan);
        for ($i = 0; $i < 6; $i++) {
            imagesetpixel($gd, $i % 3, intdiv($i, 3), $i + 1);
        }
        $image = mux_gd($gd, $format);

        expect([$image->stride(), $image->size()])->toBe([12, 24]);
        for ($i = 0; $i < 6; $i++) {
            expect(mux_pixel($format, $image->address(), 12, 3, 2, $i % 3, intdiv($i, 3)))->toBe(($i + 1) << 8 | 0xFF);
        }
    })->with([[MUX_SCAN_TOP_DOWN], [MUX_SCAN_BOTTOM_UP]]);

    it('answers memory of its own, which outlives the GdImage', function () {
        $gd = truecolor();
        imagesetpixel($gd, 0, 0, 0x112233);
        [$a, $b] = [mux_gd($gd, rgba()), mux_gd($gd, rgba())];
        imagesetpixel($gd, 0, 0, 0x445566);
        unset($gd);

        expect($a->address())->not->toBe($b->address())
            ->and(bytesAt($a, MUX_CHANNELS_RGBA))->toBe(0x112233FF);
    });

    it('takes a palette image gd made truecolor', function () {
        $gd = imagecreate(2, 1);
        imagecolorallocate($gd, 1, 2, 3);
        imagesetpixel($gd, 1, 0, imagecolorallocate($gd, 200, 100, 50));
        imagepalettetotruecolor($gd);
        $image = mux_gd($gd, rgba());

        expect(bytesAt($image, MUX_CHANNELS_RGBA, 0, 0, 2))->toBe(0x010203FF)
            ->and(bytesAt($image, MUX_CHANNELS_RGBA, 1, 0, 2))->toBe(0xC86432FF);
    });

    it('refuses what it cannot take', function (Closure $gd, Closure $to, array $refused) {
        expect(refusal(fn () => mux_gd($gd(), $to())))->toBe($refused);
    })->with([
        'a palette' => [function () {
            $gd = imagecreate(1, 1);
            imagecolorallocate($gd, 1, 2, 3);

            return $gd;
        }, fn () => rgba(), [DRAW_LIST_OUT_OF_RANGE, 'image', 1.0]],
        'too wide' => [fn () => truecolor(65536, 1), fn () => rgba(), [DRAW_LIST_OUT_OF_RANGE, 'width', 65536.0]],
        'too high' => [fn () => truecolor(1, 65536), fn () => rgba(), [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
        'a target not 32-bit' => [fn () => truecolor(), fn () => new MuxFormat(MUX_LAYOUT_RGB565), [DRAW_LIST_OUT_OF_RANGE, 'to', (float) MUX_LAYOUT_RGB565]],
    ]);

    it('takes a side of 65535', function () {
        expect(mux_gd(truecolor(65535, 1), rgba())->size())->toBe(262140);
    });

    it('is a TypeError with no GdImage, and an Error with a format that was never constructed', function () {
        $empty = (new ReflectionClass(MuxFormat::class))->newInstanceWithoutConstructor();

        expect(fn () => mux_gd(new stdClass(), rgba()))->toThrow(TypeError::class, 'GdImage')
            ->and(fn () => mux_gd(truecolor(), $empty))->toThrow(Error::class, 'never constructed');
    });
})->skip(! extension_loaded('gd'), 'gd is not loaded');
