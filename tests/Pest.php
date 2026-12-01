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
