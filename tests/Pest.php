<?php

declare(strict_types=1);

/*
| Helpers for the tests: paths and operands, and objects that write down what a picture replays onto them.
| Every expected box and rect is worked by hand.
*/

/** The segments of the triangle (x, y), (x + 10, y), (x + 10, y + 10), closed: its box is x, y, x + 10, y + 10. */
function corners(float $x = 0.0, float $y = 0.0): array
{
    return [['M', $x, $y], ['L', $x + 10, $y], ['L', $x + 10, $y + 10], ['Z']];
}

function triangle(float $x = 0.0, float $y = 0.0): DrawPath
{
    return path(corners($x, $y));
}

/** A path built a call at a time, one call for each segment of the list. */
function path(array $segments): DrawPath
{
    $path = new DrawPath();
    foreach ($segments as $numbers) {
        $kind = array_shift($numbers);
        $path->{['M' => 'moveTo', 'L' => 'lineTo', 'Q' => 'quadTo', 'C' => 'cubicTo', 'Z' => 'close'][$kind]}(...$numbers);
    }

    return $path;
}

function red(): DrawSolidPaint
{
    return new DrawSolidPaint(1.0, 0.0, 0.0, 1.0);
}

/** A stroke style of this width whose reach is half of it, unless a reach is given. */
function stroke(float $width = 2.0, ?float $reach = null): DrawStrokeStyle
{
    return new DrawStrokeStyle($width, DRAW_CAP_BUTT, DRAW_JOIN_BEVEL, 4.0, [], 0.0, $reach ?? $width / 2);
}

function matrix(float $a = 1.0, float $b = 0.0, float $c = 0.0, float $d = 1.0, float $e = 0.0, float $f = 0.0): DrawMatrix
{
    return new DrawMatrix($a, $b, $c, $d, $e, $f);
}

function move(float $x, float $y): DrawMatrix
{
    return matrix(e: $x, f: $y);
}

/** A picture that fills the triangle at (x, y). */
function pictureAt(float $x = 0.0, float $y = 0.0): DrawPicture
{
    $recording = new DrawRecording();
    $recording->fill(triangle($x, $y), red(), DRAW_FILL_NON_ZERO);

    return new DrawPicture($recording);
}

/** A picture of whatever $record records. */
function picture(Closure $record): DrawPicture
{
    $recording = new DrawRecording();
    $record($recording);

    return new DrawPicture($recording);
}

/** @return array{DrawGroup, list<DrawPicture>} A group of pictures of triangles at x = 0, 20 and 40. */
function threeAcross(): array
{
    $root = new DrawGroup();
    $pictures = [pictureAt(0.0), pictureAt(20.0), pictureAt(40.0)];
    foreach ($pictures as $picture) {
        $root->attach($picture);
    }

    return [$root, $pictures];
}

/** Writes down every call a picture plays onto it. */
class Writer
{
    /** @var list<array<int, mixed>> */
    public array $log = [];

    public function fill(DrawPath $path, object $paint, mixed $rule): string
    {
        $this->log[] = ['fill', $path, $paint, $rule];

        return 'ignored';
    }

    public function stroke(DrawPath $path, object $paint, DrawStrokeStyle $style): void
    {
        $this->log[] = ['stroke', $path, $paint, $style];
    }

    public function save(): void
    {
        $this->log[] = ['save'];
    }

    public function restore(): void
    {
        $this->log[] = ['restore'];
    }

    public function transform(DrawMatrix $matrix): void
    {
        $this->log[] = ['transform', $matrix];
    }

    public function clip(DrawPath $path): void
    {
        $this->log[] = ['clip', $path];
    }

    public function glyphs(DrawGlyphRun $run, object $paint): void
    {
        $this->log[] = ['glyphs', $run, $paint];
    }

    public function image(DrawImage $image, float $opacity, mixed $sampling, ?array $part): void
    {
        $this->log[] = ['image', $image, $opacity, $sampling, $part];
    }
}

/** What a DrawListException said: its code, $what and $value. */
function refusal(Closure $call): ?array
{
    try {
        $call();
    } catch (DrawListException $e) {
        return [$e->getCode(), $e->what, $e->value];
    }

    return null;
}

/** An image of a format and a size, with the memory that holds it. */
class Canvas
{
    public readonly MuxImage $image;

    public function __construct(public readonly MuxFormat $format, public readonly int $width, public readonly int $height)
    {
        $this->image = new MuxImage($format, $width, $height);
    }

    /** @param array{int, int, int, int} $rect */
    public function fill(array $rect, int $rgba): self
    {
        mux_fill($this->format, $this->image->address(), $this->image->stride(), $this->width, $this->height, $rect, $rgba);

        return $this;
    }

    public function pixel(int $x, int $y): int
    {
        return mux_pixel($this->format, $this->image->address(), $this->image->stride(), $this->width, $this->height, $x, $y);
    }

    /** A pixel of this memory read in another format of the same layout. */
    public function pixelAs(MuxFormat $format, int $x, int $y): int
    {
        return mux_pixel($format, $this->image->address(), $this->image->stride(), $this->width, $this->height, $x, $y);
    }

    /**
     * @param list<array{int, int, int, int}> $rects
     * @return list<array{int, int, int, int}>
     */
    public function muxInto(self $target, array $rects, int $dither = MUX_DITHER_NONE): array
    {
        return mux_rects($this->format, $this->image->address(), $this->image->stride(), $target->format, $target->image->address(),
            $target->image->stride(), $this->width, $this->height, $rects, $dither);
    }
}

/** 32-bit straight RGBA, the format a test fills its sources in. */
function rgba(): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_RGBA8888, channelOrder: MUX_CHANNELS_RGBA, alpha: MUX_ALPHA_STRAIGHT);
}

/** 32-bit premultiplied, blue first or red first: the sources the loops of their own read. */
function premultiplied(int $channels = MUX_CHANNELS_BGRA): MuxFormat
{
    return new MuxFormat(MUX_LAYOUT_RGBA8888, channelOrder: $channels, alpha: MUX_ALPHA_PREMULTIPLIED);
}

/** A $width by $height source holding one color. */
function flat(int $color, int $width = 1, int $height = 1, ?MuxFormat $format = null): Canvas
{
    return (new Canvas($format ?? rgba(), $width, $height))->fill([0, 0, $width, $height], $color);
}

/** One source pixel muxed into a 1 by 1 image of $to, read back. */
function muxed(int $color, MuxFormat $to, int $dither = MUX_DITHER_NONE, ?MuxFormat $from = null): int
{
    $target = new Canvas($to, 1, 1);
    flat($color, 1, 1, $from)->muxInto($target, [[0, 0, 1, 1]], $dither);

    return $target->pixel(0, 0);
}

/**
 * A source of every column in its own color, then every row darker: a picture to dither. With $translucent, the
 * alpha runs (x * 5 + y * 11) mod 256 over the image, so every alpha from clear to opaque is in it.
 */
function gradient(int $width, int $height, ?MuxFormat $format = null, bool $translucent = false): Canvas
{
    $canvas = new Canvas($format ?? rgba(), $width, $height);
    for ($y = 0; $y < $height; $y++) {
        for ($x = 0; $x < $width; $x++) {
            $red = intdiv($x * 255, $width - 1);
            $green = intdiv($y * 255, $height - 1);
            $blue = (($x + $y) * 7) & 0xFF;
            $alpha = $translucent ? ($x * 5 + $y * 11) & 0xFF : 0xFF;
            $canvas->fill([$x, $y, 1, 1], ($red << 24) | ($green << 16) | ($blue << 8) | $alpha);
        }
    }

    return $canvas;
}

/** The numbers of a table in src/pixel_tables.c, the committed data. */
function committed(string $table): array
{
    $source = file_get_contents(__DIR__ . '/../src/pixel_tables.c');
    preg_match('/' . $table . '\[[^\]]*\] = \{(.*?)\};/s', $source, $match);
    preg_match_all('/\d+/', $match[1], $numbers);

    return array_map('intval', $numbers[0]);
}
