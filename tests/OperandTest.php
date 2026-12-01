<?php

declare(strict_types=1);

it('keeps a matrix\'s six numbers', function (): void {
    expect((new DrawMatrix(1.0, 2.0, 3.0, 4.0, 5.0, 6.0))->toArray())->toBe([1.0, 2.0, 3.0, 4.0, 5.0, 6.0]);
});

it('refuses a matrix number that is not finite, under its letter', function (int $at, string $letter): void {
    $numbers = [1.0, 0.0, 0.0, 1.0, 0.0, 0.0];
    $numbers[$at] = INF;

    expect(refusal(fn () => new DrawMatrix(...$numbers)))->toBe([DRAW_LIST_NOT_FINITE, $letter, INF]);
})->with([[0, 'a'], [3, 'd'], [5, 'f']]);

it('keeps what a stroke style was made with', function (): void {
    $style = new DrawStrokeStyle(3.0, DRAW_CAP_SQUARE, DRAW_JOIN_ROUND, 2.0, [4, 2.5], 1.5, 7.0);

    expect([$style->width(), $style->capCode(), $style->joinCode(), $style->miterLimit(), $style->dashes(), $style->dashOffset(), $style->reach()])
        ->toBe([3.0, DRAW_CAP_SQUARE, DRAW_JOIN_ROUND, 2.0, [4.0, 2.5], 1.5, 7.0])
        ->and(stroke()->dashes())->toBe([]);
});

it('refuses a stroke style outside what it takes', function (array $change, array $expected): void {
    $arguments = array_replace(['width' => 1.0, 'cap' => 0, 'join' => 0, 'miterLimit' => 4.0, 'dashes' => [], 'dashOffset' => 0.0, 'reach' => 2.0], $change);

    expect(refusal(fn () => new DrawStrokeStyle(...$arguments)))->toBe($expected);
})->with([
    'a negative width' => [['width' => -1.0], [DRAW_LIST_OUT_OF_RANGE, 'width', -1.0]],
    'a width that is not finite' => [['width' => INF], [DRAW_LIST_NOT_FINITE, 'width', INF]],
    'a cap that is no constant' => [['cap' => 3], [DRAW_LIST_OUT_OF_RANGE, 'cap', 3.0]],
    'a join that is no constant' => [['join' => -1], [DRAW_LIST_OUT_OF_RANGE, 'join', -1.0]],
    'a miter limit below 1' => [['miterLimit' => 0.5], [DRAW_LIST_OUT_OF_RANGE, 'miterLimit', 0.5]],
    'a negative dash' => [['dashes' => [1.0, -2.0]], [DRAW_LIST_OUT_OF_RANGE, 'dashes', -2.0]],
    'a dash that is no number' => [['dashes' => [1.0, '2']], [DRAW_LIST_BAD_LIST, 'dashes', 1.0]],
    'a dash offset that is not finite' => [['dashOffset' => INF], [DRAW_LIST_NOT_FINITE, 'dashOffset', INF]],
    'a negative reach' => [['reach' => -0.5], [DRAW_LIST_OUT_OF_RANGE, 'reach', -0.5]],
]);

it('keeps a color, and refuses a component outside 0 to 1', function (): void {
    expect((new DrawSolidPaint(0.25, 0.5, 0.75, 1.0))->components())->toBe([0.25, 0.5, 0.75, 1.0])
        ->and(refusal(fn () => new DrawSolidPaint(1.5, 0.0, 0.0, 1.0)))->toBe([DRAW_LIST_OUT_OF_RANGE, 'red', 1.5])
        ->and(refusal(fn () => new DrawSolidPaint(0.0, 0.0, 0.0, -0.25)))->toBe([DRAW_LIST_OUT_OF_RANGE, 'alpha', -0.25]);
});

it('keeps a gradient as it was given', function (): void {
    $stops = [[0, 1.0, 0.0, 0.0, 1.0], [0.5, 0.0, 1.0, 0.0, 0.5], [0.5, 0, 0, 1, 1]];
    $read = [[0.0, 1.0, 0.0, 0.0, 1.0], [0.5, 0.0, 1.0, 0.0, 0.5], [0.5, 0.0, 0.0, 1.0, 1.0]];
    $linear = new DrawGradientPaint(DRAW_GRADIENT_LINEAR, [1, 2.0, 3.0, 4.0], $stops, DRAW_SPREAD_REPEAT);
    $radial = new DrawGradientPaint(DRAW_GRADIENT_RADIAL, [5.0, 6.0, 7.0], [$stops[0]], DRAW_SPREAD_REFLECT);

    expect([$linear->kind(), $linear->geometry(), $linear->stops(), $linear->spreadCode()])->toBe(['linear', [1.0, 2.0, 3.0, 4.0], $read, DRAW_SPREAD_REPEAT])
        ->and([$radial->kind(), $radial->geometry(), $radial->stops(), $radial->spreadCode()])->toBe(['radial', [5.0, 6.0, 7.0], [$read[0]], DRAW_SPREAD_REFLECT]);
});

it('refuses a gradient that is not laid out so', function (array $arguments, array $expected): void {
    expect(refusal(fn () => new DrawGradientPaint(...$arguments)))->toBe($expected);
})->with(function (): array {
    $one = [[0.0, 0.0, 0.0, 0.0, 1.0]];

    return [
        'a kind that is no constant' => [[2, [0.0, 0.0, 1.0, 0.0], $one, 0], [DRAW_LIST_OUT_OF_RANGE, 'kind', 2.0]],
        'three numbers for a line' => [[0, [0.0, 0.0, 1.0], $one, 0], [DRAW_LIST_BAD_LIST, 'geometry', 0.0]],
        'four numbers for a circle' => [[1, [0.0, 0.0, 1.0, 1.0], $one, 0], [DRAW_LIST_BAD_LIST, 'geometry', 0.0]],
        'two points that are one' => [[0, [2.0, 3.0, 2.0, 3.0], $one, 0], [DRAW_LIST_OUT_OF_RANGE, 'geometry', 0.0]],
        'a radius of 0' => [[1, [0.0, 0.0, 0.0], $one, 0], [DRAW_LIST_OUT_OF_RANGE, 'geometry', 0.0]],
        'a spread that is no constant' => [[0, [0.0, 0.0, 1.0, 0.0], $one, 3], [DRAW_LIST_OUT_OF_RANGE, 'spread', 3.0]],
        'no stop' => [[0, [0.0, 0.0, 1.0, 0.0], [], 0], [DRAW_LIST_BAD_LIST, 'stops', 0.0]],
        'a stop of four numbers' => [[0, [0.0, 0.0, 1.0, 0.0], [$one[0], [1.0, 0.0, 0.0, 0.0]], 0], [DRAW_LIST_BAD_LIST, 'stops', 1.0]],
        'a stop that is no list' => [[0, [0.0, 0.0, 1.0, 0.0], ['red'], 0], [DRAW_LIST_BAD_LIST, 'stops', 0.0]],
        'a component past 1' => [[0, [0.0, 0.0, 1.0, 0.0], [[0.0, 2.0, 0.0, 0.0, 1.0]], 0], [DRAW_LIST_OUT_OF_RANGE, 'stops', 2.0]],
        'offsets that fall' => [[0, [0.0, 0.0, 1.0, 0.0], [[0.75, 0.0, 0.0, 0.0, 1.0], [0.25, 0.0, 0.0, 0.0, 1.0]], 0], [DRAW_LIST_OUT_OF_RANGE, 'stops', 0.25]],
    ];
});

it('constructs each operand once, and cannot clone it', function (Closure $make, array $again): void {
    $operand = $make();

    expect(fn () => $operand->__construct(...$again))->toThrow(Error::class, 'is constructed once.')
        ->and(fn () => clone $operand)->toThrow(Error::class);
})->with([
    'matrix' => [fn () => matrix(), [1.0, 0.0, 0.0, 1.0, 0.0, 0.0]],
    'stroke style' => [fn () => stroke(), [1.0, 0, 0, 4.0, [1.0], 0.0, 1.0]],
    'solid paint' => [fn () => red(), [0.0, 0.0, 0.0, 1.0]],
    'gradient' => [fn () => new DrawGradientPaint(1, [0.0, 0.0, 1.0], [[0.0, 0.0, 0.0, 0.0, 1.0]], 0), [1, [0.0, 0.0, 1.0], [[0.0, 0.0, 0.0, 0.0, 1.0]], 0]],
]);

it('refuses an operand a subclass never constructed', function (): void {
    $matrix = new class extends DrawMatrix {
        public function __construct() {}
    };
    $paint = new class extends DrawSolidPaint {
        public function __construct() {}
    };
    $style = new class extends DrawStrokeStyle {
        public function __construct() {}
    };
    $recording = new DrawRecording();

    expect(fn () => $recording->transform($matrix))->toThrow(Error::class, 'was never constructed.')
        ->and(fn () => $recording->fill(triangle(), $paint, 0))->toThrow(Error::class, 'was never constructed.')
        ->and(fn () => $recording->stroke(triangle(), red(), $style))->toThrow(Error::class, 'was never constructed.')
        ->and(fn () => (new DrawGroup())->setMatrix($matrix))->toThrow(Error::class, 'was never constructed.');
});

it('can be extended, and a subclass is what a replay hands on', function (): void {
    $paint = new class(0.0, 0.0, 0.0, 1.0) extends DrawSolidPaint {};
    $style = new class(1.0, 0, 0, 4.0, [], 0.0, 1.0) extends DrawStrokeStyle {};
    $matrix = new class(1.0, 0.0, 0.0, 1.0, 0.0, 0.0) extends DrawMatrix {};
    $writer = new Writer();
    picture(function (DrawRecording $r) use ($paint, $style, $matrix): void {
        $r->transform($matrix);
        $r->stroke(triangle(), $paint, $style);
    })->replay($writer);

    expect($writer->log[0][1])->toBe($matrix)
        ->and($writer->log[1][2])->toBe($paint)
        ->and($writer->log[1][3])->toBe($style);
});

it('has final classes for what holds the tree', function (string $class, bool $final): void {
    expect((new ReflectionClass($class))->isFinal())->toBe($final);
})->with([
    [DrawRecording::class, true], [DrawPicture::class, true], [DrawGroup::class, true], [DrawComparison::class, true],
    [DrawPath::class, false], [DrawMatrix::class, false], [DrawStrokeStyle::class, false], [DrawSolidPaint::class, false], [DrawGradientPaint::class, false],
]);

it('refuses as an InvalidArgumentException', function (): void {
    expect(is_subclass_of(DrawListException::class, InvalidArgumentException::class))->toBeTrue();
});
