<?php

declare(strict_types=1);

/*
| Muxing. Every expected pixel is worked by hand from the steps in .okf/api/muxing.md; the linear-light values it
| quotes are entries of the committed table: 99 -> 8177, 100 -> 8352, 107 -> 9635, 128 -> 14146, 188 -> 32957.
*/

function bwr(): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_PLANAR, palette: [[0x000000, true, 0], [0xFF0000, false, 0]]);
}

function rgb565(int $byteOrder = MUX_BYTE_ORDER_MSB): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_RGB565, byteOrder: $byteOrder);
}

function pages(): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_MONO_PAGES, MUX_BIT_ORDER_LSB);
}

function rows(): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_MONO_ROWS);
}

describe('MuxImage', function (): void {
    it('allocates zeroed memory with packed rows', function (int $layout, int $width, int $height, int $stride, int $size): void {
        $format = new MuxFormat($layout, palette: $layout === MUX_LAYOUT_PLANAR ? [[0, true, 0], [0xFF0000, false, 0]] : []);
        $image = new MuxImage($format, $width, $height);

        expect([$image->stride(), $image->size(), $image->address() !== 0])->toBe([$stride, $size, true])
            ->and((new Canvas(rgb565(), 3, 2))->pixel(2, 1))->toBe(0x000000FF);
    })->with([
        '1-bit rows' => [MUX_LAYOUT_MONO_ROWS, 10, 3, 2, 6],
        '1-bit pages' => [MUX_LAYOUT_MONO_PAGES, 10, 12, 10, 20],
        '2-bit index' => [MUX_LAYOUT_INDEX2, 5, 2, 2, 4],
        '12-bit color' => [MUX_LAYOUT_RGB444, 3, 2, 6, 12],
        '18-bit color' => [MUX_LAYOUT_RGB666, 4, 2, 12, 24],
        'planes' => [MUX_LAYOUT_PLANAR, 9, 2, 2, 8],
    ]);

    it('is an Error before it is constructed', function (): void {
        $image = (new ReflectionClass(MuxImage::class))->newInstanceWithoutConstructor();

        expect(fn () => $image->address())->toThrow(Error::class, 'The MuxImage was never constructed.');
    });
});

describe('every layout as a target from 32 bits', function (): void {
    it('stores a color as its layout can', function (MuxFormat $to, int $color, int $expected): void {
        expect(muxed($color, $to))->toBe($expected);
    })->with([
        '1-bit rows, white' => [fn () => rows(), 0xFFFFFFFF, 0xFFFFFFFF],
        '1-bit pages, black' => [fn () => pages(), 0x000000FF, 0x000000FF],
        // gray 128: level (128 * 3 + 127) / 255 = 2, read back as round(2 / 3 * 255) = 170
        '2-bit gray' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX2), 0x808080FF, 0xAAAAAAFF],
        // (128 * 15 + 127) / 255 = 8, read back as 8 * 17 = 136
        '4-bit gray' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX4), 0x808080FF, 0x888888FF],
        '8-bit gray' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX8), 0x808080FF, 0x808080FF],
        // green 128: (128 * 15 + 127) / 255 = 8, 8 * 17 = 136
        '12-bit color' => [fn () => new MuxFormat(MUX_LAYOUT_RGB444), 0xFF8000FF, 0xFF8800FF],
        // green 128: (128 * 63 + 127) / 255 = 32, read back as round(32 / 63 * 255) = 130
        '16-bit color' => [fn () => rgb565(), 0xFF8000FF, 0xFF8200FF],
        '18-bit color' => [fn () => new MuxFormat(MUX_LAYOUT_RGB666), 0xFF8000FF, 0xFF8200FF],
        '24-bit color' => [fn () => new MuxFormat(MUX_LAYOUT_RGB888), 0xFF8000FF, 0xFF8000FF],
        '32-bit color' => [fn () => premultiplied(), 0xFF8000FF, 0xFF8000FF],
        'an index palette' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0x000000, false, 5], [0x00FF00, false, 9]]), 0x10E010FF, 0x00FF00FF],
        'planes' => [fn () => bwr(), 0xF00000FF, 0xFF0000FF],
    ]);

    it('keeps the low byte first of a 16-bit pixel apart from the high byte first', function (): void {
        $low = (new Canvas(rgb565(MUX_BYTE_ORDER_LSB), 1, 1))->fill([0, 0, 1, 1], 0xFF0000FF);

        // 0xF800 stored 00 F8, read high byte first as 0x00F8: green 7 -> 28, blue 24 -> 197
        expect($low->pixel(0, 0))->toBe(0xFF0000FF)
            ->and($low->pixelAs(rgb565(), 0, 0))->toBe(0x001CC5FF);
    });

    it('stores blue first and the bottom row first when asked', function (): void {
        $bgr = new MuxFormat(MUX_LAYOUT_RGB888, channelOrder: MUX_CHANNELS_BGR);
        $up = new MuxFormat(MUX_LAYOUT_RGB888, scan: MUX_SCAN_BOTTOM_UP);
        $canvas = (new Canvas($up, 1, 2))->fill([0, 0, 1, 1], 0x112233FF);

        expect(muxed(0x112233FF, $bgr))->toBe(0x112233FF)
            ->and((new Canvas($bgr, 1, 1))->fill([0, 0, 1, 1], 0x112233FF)->pixelAs(new MuxFormat(MUX_LAYOUT_RGB888), 0, 0))->toBe(0x332211FF)
            ->and($canvas->pixelAs(new MuxFormat(MUX_LAYOUT_RGB888), 0, 1))->toBe(0x112233FF);
    });
});

describe('rule a: alpha lands on a background', function (): void {
    it('puts a premultiplied pixel over black when the target has no white', function (): void {
        // filled straight 0xFF000080, stored (255 * 128 + 127) / 255 = 128; over black it stays 128
        expect(muxed(0xFF000080, new MuxFormat(MUX_LAYOUT_RGB888), from: premultiplied(MUX_CHANNELS_RGBA)))->toBe(0x800000FF);
    });

    it('puts a straight pixel over white when the palette holds white, over black when not', function (): void {
        $withWhite = new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0x000000, false, 0], [0xFFFFFF, false, 1], [0xFF7F7F, false, 2]]);
        $withoutWhite = new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0x000000, false, 0], [0x800000, false, 1], [0xFF7F7F, false, 2]]);

        // over white: 255, (0 * 128 + 255 * 127 + 127) / 255 = 127, 127; over black: (255 * 128 + 127) / 255 = 128, 0, 0
        expect(muxed(0xFF000080, $withWhite))->toBe(0xFF7F7FFF)
            ->and(muxed(0xFF000080, $withoutWhite))->toBe(0x800000FF);
    });

    it('puts a pixel over the paper of planes, which is white', function (): void {
        // a clear premultiplied pixel over white: 0 + 255 - 0 in each channel, the paper; over black it would be black
        expect(muxed(0x00000000, bwr(), from: premultiplied(MUX_CHANNELS_RGBA)))->toBe(0xFFFFFFFF);
    });

    it('gives a target with an alpha full alpha in its own kind', function (): void {
        expect(muxed(0xFF000080, new MuxFormat(MUX_LAYOUT_RGBA8888, channelOrder: MUX_CHANNELS_ABGR, alpha: MUX_ALPHA_STRAIGHT)))->toBe(0x800000FF)
            ->and(muxed(0xFF000080, premultiplied()))->toBe(0x800000FF);
    });

    it('caps each channel at 255 when a premultiplied color exceeds its alpha', function (): void {
        // stored green 255 at alpha 1, written in the bytes of a straight format: (255 * 255 + 0) / 1 caps at 255
        $canvas = (new Canvas(rgba(), 1, 1))->fill([0, 0, 1, 1], 0x00FF0001);

        expect($canvas->pixelAs(premultiplied(MUX_CHANNELS_RGBA), 0, 0))->toBe(0x00FF0001);
    });

    it('reads a premultiplied pixel back straight, and fills one premultiplied', function (): void {
        $canvas = (new Canvas(premultiplied(MUX_CHANNELS_RGBA), 2, 1))->fill([0, 0, 1, 1], 0xFF000080)->fill([1, 0, 1, 1], 0x12345600);

        // stored (255 * 128 + 127) / 255 = 128, read (128 * 255 + 64) / 128 = 255; alpha 0 reads 0
        expect($canvas->pixel(0, 0))->toBe(0xFF000080)
            ->and($canvas->pixelAs(rgba(), 0, 0))->toBe(0x80000080)
            ->and($canvas->pixel(1, 0))->toBe(0x00000000);
    });
});

describe('rules b and f: linear light, and the nearest level without a dither', function (): void {
    it('splits a 1-bit target between stored gray 127 and 128', function (): void {
        // Y = 13909 -> stored 127 -> level (127 + 127) / 255 = 0; Y = 14146 -> stored 128 -> level 1
        expect(muxed(0x7F7F7FFF, rows()))->toBe(0x000000FF)
            ->and(muxed(0x808080FF, rows()))->toBe(0xFFFFFFFF);
    });

    it('takes a 16-bit red channel to its nearest level in stored values', function (): void {
        // red 100: (100 * 31 + 127) / 255 = 12, read back as round(12 / 31 * 255) = 99
        expect(muxed(0x640000FF, rgb565()))->toBe(0x630000FF);
    });

    it('lights a 1-bit target in proportion to linear light under the tile', function (): void {
        $source = flat(0x808080FF, 64, 64);
        $target = new Canvas(rows(), 64, 64);
        $source->muxInto($target, [[0, 0, 64, 64]], MUX_DITHER_ORDERED);
        $lit = 0;
        for ($y = 0; $y < 64; $y++) {
            for ($x = 0; $x < 64; $x++) {
                $lit += $target->pixel($x, $y) === 0xFFFFFFFF ? 1 : 0;
            }
        }

        // Y = 14146 is lit where 14146 * 512 >= (2t + 1) * 65535: t 0 to 54, 55 thresholds, 16 cells each
        expect($lit)->toBe(880);
    });

    it('commits the linear-light table with its exact values reading back as themselves', function (): void {
        $linear = committed('px_linear');
        $stored = committed('px_stored_of');
        $back = [];
        foreach ($linear as $value => $light) {
            $back[] = $stored[$light] === $value;
        }

        expect([count($linear), $linear[0], $linear[100], $linear[128], $linear[255]])->toBe([256, 0, 8352, 14146, 65535])
            ->and(array_unique($back))->toBe([true])
            // 8264 lies 87 above 8177 (99) and 88 below 8352 (100); 10 lies 10 from 0 (0) and from 20 (1), and goes to the lower
            ->and([count($stored), $stored[8264], $stored[8265], $stored[10], $stored[11], $stored[65535]])->toBe([65536, 99, 100, 0, 1, 255]);
    });
});

describe('rule c: inks by Oklab', function (): void {
    it('takes white, black and red to the paper, the black plane and the red plane', function (int $color): void {
        expect(muxed($color, bwr()))->toBe($color);
    })->with([0xFFFFFFFF, 0x000000FF, 0xFF0000FF]);

    it('takes gray 110 to white, where the nearest in RGB would be black', function (): void {
        // cell 110 >> 3 = 13 reads as 107: linear 9635, L = floor(cbrt(9635 * 2^32)) = 34597, 30938 from white's 65535
        $format = new MuxFormat(MUX_LAYOUT_INDEX2, palette: [[0x000000, false, 0], [0xFFFFFF, false, 1]]);

        expect(muxed(0x6E6E6EFF, $format))->toBe(0xFFFFFFFF);
    });

    it('gives a tie to the earlier ink', function (): void {
        $reader = new MuxFormat(MUX_LAYOUT_INDEX2, palette: [[0xFF0000, false, 3], [0x0000FF, false, 1]]);
        $three = new Canvas(new MuxFormat(MUX_LAYOUT_INDEX2, palette: [[0xFF0000, false, 3], [0xFF0000, false, 1]]), 1, 1);
        $one = new Canvas(new MuxFormat(MUX_LAYOUT_INDEX2, palette: [[0xFF0000, false, 1], [0xFF0000, false, 3]]), 1, 1);
        flat(0xFF0000FF)->muxInto($three, [[0, 0, 1, 1]]);
        flat(0xFF0000FF)->muxInto($one, [[0, 0, 1, 1]]);

        expect($three->pixelAs($reader, 0, 0))->toBe(0xFF0000FF)
            ->and($one->pixelAs($reader, 0, 0))->toBe(0x0000FFFF);
    });

    it('commits matrices whose rows sum to 65536, and to 65536, 0 and 0', function (): void {
        $source = file_get_contents(__DIR__ . '/../src/pixels.c');
        $matrix = function (string $name) use ($source): array {
            preg_match('/' . $name . '\[3\]\[3\] = \{(.*?)\};/s', $source, $match);
            preg_match_all('/-?\d+/', $match[1], $numbers);

            return array_chunk(array_map('intval', $numbers[0]), 3);
        };

        expect(array_map('array_sum', $matrix('px_lms_of')))->toBe([65536, 65536, 65536])
            ->and(array_map('array_sum', $matrix('px_lab_of')))->toBe([65536, 0, 0]);
    });

    it('never takes a gray to a colored ink', function (int $gray, int $ink): void {
        // The cell of gray g is (g >> 3 << 3) | (g >> 5): 0, 66, 132, 198, 255, each a gray ink of the palette at
        // distance 0. The colored ink 0x848485 comes first and would win a tie, but a gray has a = b = 0 and it has
        // not, so its distance is above 0.
        $format = new MuxFormat(MUX_LAYOUT_INDEX8, palette: [
            [0x848485, false, 9], [0x000000, false, 0], [0x424242, false, 1], [0x848484, false, 2], [0xC6C6C6, false, 3], [0xFFFFFF, false, 4],
        ]);

        expect(muxed(($gray * 0x01010100) | 0xFF, $format))->toBe(($ink << 8) | 0xFF);
    })->with([[0, 0x000000], [64, 0x424242], [128, 0x848484], [192, 0xC6C6C6], [255, 0xFFFFFF]]);
});

describe('rule d: the ordered dither', function (): void {
    it('commits a tile of each threshold 16 times', function (): void {
        $tile = committed('px_noise');
        $counts = array_count_values($tile);
        ksort($counts);

        expect(count($tile))->toBe(4096)
            ->and($counts)->toBe(array_fill(0, 256, 16))
            ->and(hash('sha256', pack('C*', ...$tile)))->toBe('7901306cb7f24967a608a053a5b6b45ecc7c8231d67e3e2e5e37ad2764c6086a');
    });

    it('takes a 16-bit red channel up or down by the threshold at the pixel', function (): void {
        // red 100 lies 175 above level 12 (99 -> 8177) of a gap of 1458 to level 13 (107 -> 9635): level 13 where
        // 175 * 512 >= (2t + 1) * 1458, t 0 to 30. The tile holds 30 at (34, 1) and 31 at (26, 0).
        $target = new Canvas(rgb565(), 64, 2);
        flat(0x640000FF, 64, 2)->muxInto($target, [[0, 0, 64, 2]], MUX_DITHER_ORDERED);

        expect($target->pixel(34, 1))->toBe(0x6B0000FF)
            ->and($target->pixel(26, 0))->toBe(0x630000FF);
    });

    it('gives a rect muxed alone the bytes it has in a whole image', function (MuxFormat $from, MuxFormat $to, int $width, int $height, array $rect): void {
        $source = gradient($width, $height, $from);
        $whole = new Canvas($to, $width, $height);
        $alone = new Canvas($to, $width, $height);
        $source->muxInto($whole, [[0, 0, $width, $height]], MUX_DITHER_ORDERED);
        $grown = $source->muxInto($alone, [$rect], MUX_DITHER_ORDERED)[0];
        $same = [];
        for ($y = $grown[1]; $y < $grown[1] + $grown[3]; $y++) {
            for ($x = $grown[0]; $x < $grown[0] + $grown[2]; $x++) {
                $same[] = $whole->pixel($x, $y) === $alone->pixel($x, $y);
            }
        }

        expect(array_unique($same))->toBe([true]);
    })->with([
        '16-bit color' => [fn () => premultiplied(), fn () => rgb565(), 80, 70, [13, 9, 16, 14]],
        '18-bit color' => [fn () => premultiplied(MUX_CHANNELS_RGBA), fn () => new MuxFormat(MUX_LAYOUT_RGB666), 80, 70, [13, 9, 16, 14]],
        '1-bit pages' => [fn () => premultiplied(), fn () => pages(), 128, 64, [21, 11, 25, 12]],
        '1-bit rows' => [fn () => premultiplied(), fn () => rows(), 72, 40, [5, 3, 20, 9]],
        'inks' => [fn () => rgba(), fn () => new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0, false, 0], [0xFFFFFF, false, 1], [0xFF0000, false, 2], [0xFFFF00, false, 3]]), 70, 40, [9, 7, 21, 13]],
    ]);

    it('writes from its own loops the bytes the general route writes from the same premultiplied pixels', function (int $channels, MuxFormat $to, int $dither): void {
        // ARGB premultiplied takes the general route; RGBA and BGRA premultiplied take the loops of their own. A rect at
        // an odd place grows under 1-bit targets, and one at the corner is clipped by the image.
        $rects = [[5, 3, 21, 11], [67, 45, 3, 5]];
        $own = new Canvas($to, 70, 50);
        $general = new Canvas($to, 70, 50);
        $answered = gradient(70, 50, premultiplied($channels), true)->muxInto($own, $rects, $dither);
        $expected = gradient(70, 50, premultiplied(MUX_CHANNELS_ARGB), true)->muxInto($general, $rects, $dither);
        $same = [];
        for ($y = 0; $y < 50; $y++) {
            for ($x = 0; $x < 70; $x++) {
                $same[] = $own->pixel($x, $y) === $general->pixel($x, $y);
            }
        }

        expect($answered)->toBe($expected)
            ->and(array_unique($same))->toBe([true]);
    })->with([
        'from BGRA' => [MUX_CHANNELS_BGRA],
        'from RGBA' => [MUX_CHANNELS_RGBA],
    ])->with([
        'to 16-bit color' => [fn () => rgb565()],
        'to 18-bit color' => [fn () => new MuxFormat(MUX_LAYOUT_RGB666)],
        'to 1-bit pages' => [fn () => pages()],
        'to 1-bit rows' => [fn () => rows()],
    ])->with([
        'under NONE' => [MUX_DITHER_NONE],
        'under ORDERED' => [MUX_DITHER_ORDERED],
    ]);

    it('grows and clips the rects its own loops write', function (): void {
        expect(gradient(70, 50, premultiplied(), true)->muxInto(new Canvas(pages(), 70, 50), [[5, 3, 21, 11], [67, 45, 3, 5]]))
            ->toBe([[5, 0, 21, 16], [67, 40, 3, 10]])
            ->and(gradient(70, 50, premultiplied(), true)->muxInto(new Canvas(rows(), 70, 50), [[5, 3, 21, 11], [67, 45, 3, 5]]))
            ->toBe([[0, 3, 32, 11], [64, 45, 6, 5]]);
    });
});

describe('rule e: the diffused dither', function (): void {
    it('carries error in linear light, serpentine, and answers the whole image', function (): void {
        // Y 32957: (0, 0) white, error -32578; (1, 0) 32957 - 14254 = 18703, black; row 1 from the right:
        // (1, 1) 32957 + 3808 = 36765, white; (0, 1) 32957 - 6674 - 12588 = 13695, black
        $target = new Canvas(rows(), 2, 2);
        $written = flat(0xBCBCBCFF, 2, 2)->muxInto($target, [[1, 1, 1, 1]], MUX_DITHER_DIFFUSED);

        expect($written)->toBe([[0, 0, 2, 2]])
            ->and([$target->pixel(0, 0), $target->pixel(1, 0), $target->pixel(0, 1), $target->pixel(1, 1)])
            ->toBe([0xFFFFFFFF, 0x000000FF, 0x000000FF, 0xFFFFFFFF]);
    });
});

describe('rule g: a rect grows to what the target can address', function (): void {
    it('answers the grown rect', function (MuxFormat $to, int $width, int $height, array $rect, array $grown): void {
        expect(flat(0xFFFFFFFF, $width, $height)->muxInto(new Canvas($to, $width, $height), [$rect]))->toBe([$grown]);
    })->with([
        '1-bit pages: rows in eights' => [fn () => pages(), 16, 20, [3, 9, 2, 2], [3, 8, 2, 8]],
        '1-bit pages, clipped' => [fn () => pages(), 16, 20, [3, 17, 2, 2], [3, 16, 2, 4]],
        '1-bit pages, bottom up' => [fn () => new MuxFormat(MUX_LAYOUT_MONO_PAGES, scan: MUX_SCAN_BOTTOM_UP), 4, 12, [0, 0, 1, 1], [0, 0, 1, 4]],
        '1-bit rows: columns in eights' => [fn () => rows(), 20, 2, [3, 1, 2, 1], [0, 1, 8, 1]],
        '1-bit rows, clipped' => [fn () => rows(), 10, 2, [9, 0, 1, 1], [8, 0, 2, 1]],
        'planes: columns in eights' => [fn () => bwr(), 20, 2, [9, 0, 2, 2], [8, 0, 8, 2]],
        '2-bit index: in fours' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX2), 20, 2, [5, 0, 4, 1], [4, 0, 8, 1]],
        '4-bit index: in twos' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX4), 20, 2, [5, 0, 2, 1], [4, 0, 4, 1]],
        '12-bit color: in twos' => [fn () => new MuxFormat(MUX_LAYOUT_RGB444), 20, 2, [5, 0, 1, 1], [4, 0, 2, 1]],
        '16-bit color: not at all' => [fn () => rgb565(), 20, 2, [5, 1, 3, 1], [5, 1, 3, 1]],
    ]);

    it('writes every pixel of the grown rect, and none past it', function (): void {
        $target = new Canvas(rows(), 20, 1);
        flat(0xFFFFFFFF, 20, 1)->muxInto($target, [[9, 0, 1, 1]]);

        expect([$target->pixel(7, 0), $target->pixel(8, 0), $target->pixel(15, 0), $target->pixel(16, 0)])
            ->toBe([0x000000FF, 0xFFFFFFFF, 0xFFFFFFFF, 0x000000FF]);
    });
});

describe('the same format', function (): void {
    it('copies the words of each grown rect, under every dither, and nothing outside it', function (MuxFormat $format, array $grownRect, int $dither): void {
        $source = gradient(20, 9, $format, true);
        $target = (new Canvas($format, 20, 9))->fill([0, 0, 20, 9], 0x336699FF);
        $grown = $source->muxInto($target, [[5, 2, 3, 4]], $dither);
        $inside = $outside = [];
        for ($y = 0; $y < 9; $y++) {
            for ($x = 0; $x < 20; $x++) {
                $in = $x >= $grownRect[0] && $x < $grownRect[0] + $grownRect[2] && $y >= $grownRect[1] && $y < $grownRect[1] + $grownRect[3];
                if ($in) {
                    $inside[] = $target->pixel($x, $y) === $source->pixel($x, $y);
                } else {
                    $outside[] = $target->pixel($x, $y) === $target->pixelAs($format, 0, 0);
                }
            }
        }

        expect($grown)->toBe([$grownRect])
            ->and(array_unique($inside))->toBe([true])
            ->and(array_unique($outside))->toBe([true]);
    })->with([
        'inks, columns in twos' => [fn () => new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0, false, 0], [0xFFFFFF, false, 1], [0xFF0000, false, 2], [0x336699, false, 3]]), [4, 2, 4, 4]],
        '16-bit color' => [fn () => rgb565(), [5, 2, 3, 4]],
        '32-bit color with alpha' => [fn () => premultiplied(), [5, 2, 3, 4]],
    ])->with([
        'under NONE' => [MUX_DITHER_NONE],
        'under ORDERED' => [MUX_DITHER_ORDERED],
        'under DIFFUSED' => [MUX_DITHER_DIFFUSED],
    ]);

    it('keeps a translucent pixel translucent: no alpha is laid', function (): void {
        $source = flat(0xFF000080, 1, 1, premultiplied());
        $target = new Canvas(premultiplied(), 1, 1);
        $source->muxInto($target, [[0, 0, 1, 1]]);

        expect($target->pixel(0, 0))->toBe(0xFF000080);
    });
});

describe('no rects', function (): void {
    it('does no work and answers no rect, under every dither', function (int $dither): void {
        $target = (new Canvas(rows(), 8, 2))->fill([0, 0, 8, 2], 0xFFFFFFFF);

        expect(flat(0x000000FF, 8, 2)->muxInto($target, [], $dither))->toBe([])
            ->and([$target->pixel(0, 0), $target->pixel(7, 1)])->toBe([0xFFFFFFFF, 0xFFFFFFFF]);
    })->with(['NONE' => [MUX_DITHER_NONE], 'ORDERED' => [MUX_DITHER_ORDERED], 'DIFFUSED' => [MUX_DITHER_DIFFUSED]]);
});

describe('refusals', function (): void {
    it('refuses a format part it cannot keep, by name', function (array $arguments, array $expected): void {
        expect(refusal(fn () => new MuxFormat(...$arguments)))->toBe($expected);
    })->with([
        'a layout past the constants' => [[11], [DRAW_LIST_OUT_OF_RANGE, 'layout', 11.0]],
        'a negative layout' => [[-1], [DRAW_LIST_OUT_OF_RANGE, 'layout', -1.0]],
        'a bit order of no constant' => [[MUX_LAYOUT_MONO_ROWS, 2], [DRAW_LIST_OUT_OF_RANGE, 'bitOrder', 2.0]],
        'low bit first in 8-bit index' => [[MUX_LAYOUT_INDEX8, MUX_BIT_ORDER_LSB], [DRAW_LIST_OUT_OF_RANGE, 'bitOrder', 1.0]],
        'low bit first in 16-bit color' => [[MUX_LAYOUT_RGB565, MUX_BIT_ORDER_LSB], [DRAW_LIST_OUT_OF_RANGE, 'bitOrder', 1.0]],
        'a byte order of no constant' => [[MUX_LAYOUT_RGB565, 'byteOrder' => 2], [DRAW_LIST_OUT_OF_RANGE, 'byteOrder', 2.0]],
        'a byte order past every constant' => [[MUX_LAYOUT_RGB565, 'byteOrder' => 11], [DRAW_LIST_OUT_OF_RANGE, 'byteOrder', 11.0]],
        'low byte first in 18-bit color' => [[MUX_LAYOUT_RGB666, 'byteOrder' => MUX_BYTE_ORDER_LSB], [DRAW_LIST_OUT_OF_RANGE, 'byteOrder', 1.0]],
        'low byte first in 1-bit rows' => [[MUX_LAYOUT_MONO_ROWS, 'byteOrder' => MUX_BYTE_ORDER_LSB], [DRAW_LIST_OUT_OF_RANGE, 'byteOrder', 1.0]],
        '4 channels in 16-bit color' => [[MUX_LAYOUT_RGB565, 'channelOrder' => MUX_CHANNELS_BGRA], [DRAW_LIST_OUT_OF_RANGE, 'channelOrder', 3.0]],
        '3 channels in 32-bit color' => [[MUX_LAYOUT_RGBA8888, 'channelOrder' => MUX_CHANNELS_RGB, 'alpha' => MUX_ALPHA_STRAIGHT], [DRAW_LIST_OUT_OF_RANGE, 'channelOrder', 0.0]],
        'channels in 1-bit rows' => [[MUX_LAYOUT_MONO_ROWS, 'channelOrder' => MUX_CHANNELS_BGR], [DRAW_LIST_OUT_OF_RANGE, 'channelOrder', 1.0]],
        'a scan of no constant' => [[MUX_LAYOUT_RGB888, 'scan' => 2], [DRAW_LIST_OUT_OF_RANGE, 'scan', 2.0]],
        'an alpha of no constant' => [[MUX_LAYOUT_RGBA8888, 'channelOrder' => MUX_CHANNELS_RGBA, 'alpha' => 3], [DRAW_LIST_OUT_OF_RANGE, 'alpha', 3.0]],
        'an alpha in 24-bit color' => [[MUX_LAYOUT_RGB888, 'alpha' => MUX_ALPHA_STRAIGHT], [DRAW_LIST_OUT_OF_RANGE, 'alpha', 1.0]],
        'no alpha in 32-bit color' => [[MUX_LAYOUT_RGBA8888, 'channelOrder' => MUX_CHANNELS_RGBA], [DRAW_LIST_OUT_OF_RANGE, 'alpha', 0.0]],
        'a palette in 16-bit color' => [[MUX_LAYOUT_RGB565, 'palette' => [[0, false, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'planes with no palette' => [[MUX_LAYOUT_PLANAR], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a seventeenth ink' => [[MUX_LAYOUT_PLANAR, 'palette' => array_fill(0, 17, [0, false, 0])], [DRAW_LIST_BAD_LIST, 'palette', 17.0]],
        'five inks at 2 bits' => [[MUX_LAYOUT_INDEX2, 'palette' => [[0, false, 0], [1, false, 1], [2, false, 2], [3, false, 3], [4, false, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 5.0]],
        'a code past 2 bits' => [[MUX_LAYOUT_INDEX2, 'palette' => [[0, false, 0], [1, false, 4]]], [DRAW_LIST_BAD_LIST, 'palette', 1.0]],
        'a code past 4 bits' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0, false, 16]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a code past 255' => [[MUX_LAYOUT_INDEX8, 'palette' => [[0, false, 256]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a negative code' => [[MUX_LAYOUT_INDEX8, 'palette' => [[0, false, 0], [1, false, -1]]], [DRAW_LIST_BAD_LIST, 'palette', 1.0]],
        'a code given twice' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0, false, 2], [0xFFFFFF, false, 2]]], [DRAW_LIST_BAD_LIST, 'palette', 1.0]],
        'an inverted ink in an index' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0, true, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a code in planes' => [[MUX_LAYOUT_PLANAR, 'palette' => [[0, true, 1]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a color past 0xFFFFFF' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0x1000000, false, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'a negative color' => [[MUX_LAYOUT_INDEX4, 'palette' => [[-1, false, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'an ink that is not three' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0, false]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'an ink of the wrong types' => [[MUX_LAYOUT_INDEX4, 'palette' => [[0, 1, 0]]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
        'an ink that is no list' => [[MUX_LAYOUT_INDEX4, 'palette' => [7]], [DRAW_LIST_BAD_LIST, 'palette', 0.0]],
    ]);

    it('names the code given twice and the limit of inks', function (): void {
        $twice = fn () => new MuxFormat(MUX_LAYOUT_INDEX4, palette: [[0, false, 2], [0xFFFFFF, false, 2]]);
        $seventeen = fn () => new MuxFormat(MUX_LAYOUT_PLANAR, palette: array_fill(0, 17, [0, false, 0]));

        expect($twice)->toThrow(DrawListException::class, 'got the code 2 again at 1')
            ->and($seventeen)->toThrow(DrawListException::class, 'palette holds at most 16 inks, got 17.');
    });

    it('refuses an image size outside 1 to 65535', function (int $width, int $height, array $expected): void {
        expect(refusal(fn () => new MuxImage(rgb565(), $width, $height)))->toBe($expected);
    })->with([
        'a width of 0' => [0, 1, [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
        'a height past 65535' => [1, 65536, [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
    ]);

    it('refuses what mux_rects() cannot act on', function (Closure $call, array $expected): void {
        expect(refusal($call))->toBe($expected);
    })->with([
        'a source address of 0' => [fn () => muxRects(fromAddress: 0), [DRAW_LIST_OUT_OF_RANGE, 'fromAddress', 0.0]],
        'a target address of 0' => [fn () => muxRects(toAddress: 0), [DRAW_LIST_OUT_OF_RANGE, 'toAddress', 0.0]],
        'a source stride under a row' => [fn () => muxRects(fromStride: 7), [DRAW_LIST_OUT_OF_RANGE, 'fromStride', 7.0]],
        'a negative source stride' => [fn () => muxRects(fromStride: -8), [DRAW_LIST_OUT_OF_RANGE, 'fromStride', -8.0]],
        'a target stride under a row' => [fn () => muxRects(toStride: 3), [DRAW_LIST_OUT_OF_RANGE, 'toStride', 3.0]],
        'a width of 0' => [fn () => muxRects(width: 0), [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
        'a width past 65535' => [fn () => muxRects(width: 65536), [DRAW_LIST_OUT_OF_RANGE, 'width', 65536.0]],
        'a height of 0' => [fn () => muxRects(height: 0), [DRAW_LIST_OUT_OF_RANGE, 'height', 0.0]],
        'a height past 65535' => [fn () => muxRects(height: 65536), [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
        'a dither of no constant' => [fn () => muxRects(dither: 3), [DRAW_LIST_OUT_OF_RANGE, 'dither', 3.0]],
        'a negative dither' => [fn () => muxRects(dither: -1), [DRAW_LIST_OUT_OF_RANGE, 'dither', -1.0]],
        'a rect past the image' => [fn () => muxRects(rects: [[0, 0, 2, 2], [1, 1, 2, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 1.0]],
        'a rect at a negative x' => [fn () => muxRects(rects: [[-1, 0, 1, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect at a negative y' => [fn () => muxRects(rects: [[0, -1, 1, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'an empty rect' => [fn () => muxRects(rects: [[0, 0, 0, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect of no height' => [fn () => muxRects(rects: [[0, 0, 1, 0]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect at x PHP_INT_MAX' => [fn () => muxRects(rects: [[PHP_INT_MAX, 0, 1, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect at y PHP_INT_MAX' => [fn () => muxRects(rects: [[0, PHP_INT_MAX, 1, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect of width PHP_INT_MAX' => [fn () => muxRects(rects: [[1, 0, PHP_INT_MAX, 1]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect of height PHP_INT_MAX' => [fn () => muxRects(rects: [[0, 1, 1, PHP_INT_MAX]]), [DRAW_LIST_OUT_OF_RANGE, 'rects', 0.0]],
        'a rect that is not four ints' => [fn () => muxRects(rects: [[0, 0, 1]]), [DRAW_LIST_BAD_LIST, 'rects', 0.0]],
        'a rect of a float' => [fn () => muxRects(rects: [[0, 0, 1.0, 1]]), [DRAW_LIST_BAD_LIST, 'rects', 0.0]],
        'a rect that is no list' => [fn () => muxRects(rects: [5]), [DRAW_LIST_BAD_LIST, 'rects', 0.0]],
    ]);

    it('refuses what mux_pixel() cannot act on', function (array $change, array $expected): void {
        $canvas = new Canvas(rgb565(), 2, 2);
        $arguments = array_replace(['address' => $canvas->image->address(), 'stride' => 4, 'width' => 2, 'height' => 2, 'x' => 0, 'y' => 0], $change);

        expect(refusal(fn () => mux_pixel($canvas->format, ...$arguments)))->toBe($expected);
    })->with([
        'an address of 0' => [['address' => 0], [DRAW_LIST_OUT_OF_RANGE, 'address', 0.0]],
        'a stride under a row' => [['stride' => 3], [DRAW_LIST_OUT_OF_RANGE, 'stride', 3.0]],
        'a width of 0' => [['width' => 0], [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
        'a height past 65535' => [['height' => 65536], [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
        'an x past the image' => [['x' => 2], [DRAW_LIST_OUT_OF_RANGE, 'x', 2.0]],
        'a negative x' => [['x' => -1], [DRAW_LIST_OUT_OF_RANGE, 'x', -1.0]],
        'a y past the image' => [['y' => 2], [DRAW_LIST_OUT_OF_RANGE, 'y', 2.0]],
        'a negative y' => [['y' => -1], [DRAW_LIST_OUT_OF_RANGE, 'y', -1.0]],
    ]);

    it('refuses what mux_fill() cannot act on', function (array $change, array $expected): void {
        $canvas = new Canvas(rgb565(), 2, 2);
        $arguments = array_replace(['address' => $canvas->image->address(), 'stride' => 4, 'width' => 2, 'height' => 2, 'rect' => [0, 0, 1, 1], 'rgba' => 0], $change);

        expect(refusal(fn () => mux_fill($canvas->format, ...$arguments)))->toBe($expected);
    })->with([
        'an address of 0' => [['address' => 0], [DRAW_LIST_OUT_OF_RANGE, 'address', 0.0]],
        'a stride under a row' => [['stride' => 3], [DRAW_LIST_OUT_OF_RANGE, 'stride', 3.0]],
        'a width of 0' => [['width' => 0], [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
        'a height past 65535' => [['height' => 65536], [DRAW_LIST_OUT_OF_RANGE, 'height', 65536.0]],
        'a rect past the image' => [['rect' => [1, 0, 1, 3]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect at a negative x' => [['rect' => [-1, 0, 1, 1]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect at x PHP_INT_MAX' => [['rect' => [PHP_INT_MAX, 0, 1, 1]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect at y PHP_INT_MAX' => [['rect' => [0, PHP_INT_MAX, 1, 1]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect of width PHP_INT_MAX' => [['rect' => [1, 0, PHP_INT_MAX, 1]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect of height PHP_INT_MAX' => [['rect' => [0, 1, 1, PHP_INT_MAX]], [DRAW_LIST_OUT_OF_RANGE, 'rect', 0.0]],
        'a rect that is not four ints' => [['rect' => [0, 0, 1]], [DRAW_LIST_BAD_LIST, 'rect', 0.0]],
        'a color past 32 bits' => [['rgba' => 0x100000000], [DRAW_LIST_OUT_OF_RANGE, 'rgba', 4294967296.0]],
        'a negative color' => [['rgba' => -1], [DRAW_LIST_OUT_OF_RANGE, 'rgba', -1.0]],
    ]);

    it('leaves the image as it was when a rect at PHP_INT_MAX is refused', function (): void {
        $canvas = (new Canvas(new MuxFormat(MUX_LAYOUT_RGB888), 4, 1))->fill([0, 0, 4, 1], 0x102030FF);
        refusal(fn () => $canvas->fill([PHP_INT_MAX, 0, 1, 1], 0xAABBCCFF));

        expect([$canvas->pixel(0, 0), $canvas->pixel(3, 0)])->toBe([0x102030FF, 0x102030FF]);
    });

    it('is an Error to use a format that was never constructed', function (Closure $call): void {
        expect($call)->toThrow(Error::class, 'The MuxFormat was never constructed.');
    })->with([
        'in MuxImage' => [fn () => new MuxImage(unconstructed(MuxFormat::class), 1, 1)],
        'as the source of mux_rects()' => [function (): void {
            $t = new Canvas(rgb565(), 2, 2);
            mux_rects(unconstructed(MuxFormat::class), $t->image->address(), 4, $t->format, $t->image->address(), 4, 2, 2, [], MUX_DITHER_NONE);
        }],
        'as the target of mux_rects()' => [function (): void {
            $t = new Canvas(rgb565(), 2, 2);
            mux_rects($t->format, $t->image->address(), 4, unconstructed(MuxFormat::class), $t->image->address(), 4, 2, 2, [], MUX_DITHER_NONE);
        }],
        'in mux_pixel()' => [fn () => mux_pixel(unconstructed(MuxFormat::class), 1, 4, 2, 2, 0, 0)],
        'in mux_fill()' => [fn () => mux_fill(unconstructed(MuxFormat::class), 1, 4, 2, 2, [0, 0, 1, 1], 0)],
    ]);

    it('is an Error to construct a format or an image twice', function (): void {
        $format = rgb565();
        $image = new MuxImage($format, 1, 1);

        expect(fn () => $format->__construct(MUX_LAYOUT_RGB888))->toThrow(Error::class, 'A MuxFormat is constructed once.')
            ->and(fn () => $image->__construct($format, 2, 2))->toThrow(Error::class, 'A MuxImage is constructed once.')
            ->and($image->stride())->toBe(2);
    });

    it('is an Error to clone a format or an image', function (): void {
        $format = rgb565();

        expect(fn () => clone $format)->toThrow(Error::class, 'Trying to clone an uncloneable object of class MuxFormat')
            ->and(fn () => clone new MuxImage($format, 1, 1))->toThrow(Error::class, 'Trying to clone an uncloneable object of class MuxImage');
    });

    it('is an Error to read an image that was never constructed', function (string $method): void {
        expect(fn () => unconstructed(MuxImage::class)->{$method}())->toThrow(Error::class, 'The MuxImage was never constructed.');
    })->with(['address', 'stride', 'size']);
});

/** mux_rects() from 2 by 2 straight RGBA to 2 by 2 16-bit color, with one argument changed. */
function muxRects(mixed ...$change): array
{
    $source = flat(0, 2, 2);
    $target = new Canvas(rgb565(), 2, 2);
    $arguments = array_replace([
        'fromAddress' => $source->image->address(), 'fromStride' => 8, 'toAddress' => $target->image->address(), 'toStride' => 4,
        'width' => 2, 'height' => 2, 'rects' => [[0, 0, 1, 1]], 'dither' => MUX_DITHER_NONE,
    ], $change);

    return mux_rects($source->format, $arguments['fromAddress'], $arguments['fromStride'], $target->format, $arguments['toAddress'],
        $arguments['toStride'], $arguments['width'], $arguments['height'], $arguments['rects'], $arguments['dither']);
}

function unconstructed(string $class): object
{
    return (new ReflectionClass($class))->newInstanceWithoutConstructor();
}
