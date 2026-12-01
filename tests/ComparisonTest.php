<?php

declare(strict_types=1);

it('reports everything the first time, and nothing when nothing differs', function (): void {
    [$root] = threeAcross();
    $compare = new DrawComparison($root);

    expect($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0], [20.0, 0.0, 10.0, 10.0], [40.0, 0.0, 10.0, 10.0]])
        ->and($compare->differences())->toBe([]);
});

it('reports an added picture, and the box of a removed one', function (): void {
    [$root, $pictures] = threeAcross();
    $compare = new DrawComparison($root);
    $compare->differences();

    $root->attach(pictureAt(60.0));

    expect($compare->differences())->toBe([[60.0, 0.0, 10.0, 10.0]]);

    $root->detach($pictures[1]);

    expect($compare->differences())->toBe([[20.0, 0.0, 10.0, 10.0]]);
});

it('reports what is new in the new order and then what is gone in the old order', function (): void {
    [$root, $pictures] = threeAcross();
    $compare = new DrawComparison($root);
    $compare->differences();

    $root->detach($pictures[0]);
    $root->detach($pictures[1]);
    $root->attach(pictureAt(60.0));

    expect($compare->differences())->toBe([[60.0, 0.0, 10.0, 10.0], [0.0, 0.0, 10.0, 10.0], [20.0, 0.0, 10.0, 10.0]]);
});

it('reports the old box and then the new one of everything under a group that moved', function (): void {
    $root = new DrawGroup();
    $moving = new DrawGroup();
    $root->attach($moving);
    $root->attach(pictureAt(100.0));
    $moving->attach(pictureAt(0.0));
    $moving->attach(pictureAt(20.0));
    $compare = new DrawComparison($root);
    $compare->differences();

    $moving->setMatrix(move(0.0, 50.0));

    expect($compare->differences())->toBe([
        [0.0, 0.0, 10.0, 10.0], [0.0, 50.0, 10.0, 10.0],
        [20.0, 0.0, 10.0, 10.0], [20.0, 50.0, 10.0, 10.0],
    ]);
});

it('puts a box through every matrix above it, its own group\'s included', function (): void {
    // (5, 0)-(15, 10) scaled by 2 is (10, 0)-(30, 20), then moved by (100, 0).
    $root = new DrawGroup();
    $root->setMatrix(move(100.0, 0.0));
    $inner = new DrawGroup();
    $inner->setMatrix(matrix(2.0, 0.0, 0.0, 2.0, 0.0, 0.0));
    $root->attach($inner);
    $inner->attach(pictureAt(5.0));

    $compare = new DrawComparison($root);
    expect($compare->differences())->toBe([[110.0, 0.0, 20.0, 20.0]]);
});

it('reports a box once when only what applies to it changed', function (Closure $change): void {
    [$root] = threeAcross();
    $compare = new DrawComparison($root);
    $compare->differences();

    $change($root);

    expect($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0], [20.0, 0.0, 10.0, 10.0], [40.0, 0.0, 10.0, 10.0]])
        ->and($compare->differences())->toBe([]);
})->with([
    'opacity' => [fn (DrawGroup $g) => $g->setOpacity(0.5)],
    'clip' => [fn (DrawGroup $g) => $g->setClipPath(triangle())],
    'opacity to nothing' => [fn (DrawGroup $g) => $g->setOpacity(0.0)],
]);

it('finds the same state when a clip or a matrix is set again to the same bytes and numbers', function (): void {
    [$root] = threeAcross();
    $compare = new DrawComparison($root);
    $root->setClipPath(triangle());
    $root->setMatrix(move(1.0, 1.0));
    $compare->differences();

    $root->setClipPath(null);
    $root->setClipPath(triangle());
    $root->setMatrix(null);
    $root->setMatrix(move(1.0, 1.0));

    expect($compare->differences())->toBe([]);
});

it('finds the same state when an identity matrix is put over none', function (): void {
    [$root] = threeAcross();
    $compare = new DrawComparison($root);
    $compare->differences();

    $root->setMatrix(move(0.0, 0.0));

    expect($compare->differences())->toBe([]);
});

it('compares each clip with the matrix it is under', function (): void {
    // The clip moves from the inner group to the outer one: the same bytes under another matrix.
    $root = new DrawGroup();
    $outer = new DrawGroup();
    $inner = new DrawGroup();
    $inner->setMatrix(move(7.0, 0.0));
    $root->attach($outer);
    $outer->attach($inner);
    $inner->attach(pictureAt());
    $inner->setClipPath(triangle());
    $compare = new DrawComparison($root);
    $compare->differences();

    $inner->setClipPath(null);
    $outer->setClipPath(triangle());

    expect($compare->differences())->toBe([[7.0, 0.0, 10.0, 10.0]]);
});

it('reports only the picture that left its place in the order', function (): void {
    [$root, $pictures] = threeAcross();
    $compare = new DrawComparison($root);
    $compare->differences();

    $root->detach($pictures[0]);
    $root->attach($pictures[0]);

    expect($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0]]);
});

it('keeps the longest run that kept its order', function (): void {
    $root = new DrawGroup();
    $pictures = array_map(fn (int $i) => pictureAt($i * 20.0), range(0, 5));
    array_map($root->attach(...), $pictures);
    $compare = new DrawComparison($root);
    $compare->differences();

    // 0 1 2 3 4 5 becomes 3 0 1 2 5 4: the run 0 1 2 4 stays, and 3 and 5 moved.
    array_map($root->detach(...), $pictures);
    foreach ([3, 0, 1, 2, 5, 4] as $i) {
        $root->attach($pictures[$i]);
    }

    expect($compare->differences())->toBe([[60.0, 0.0, 10.0, 10.0], [100.0, 0.0, 10.0, 10.0]]);
});

it('reports a picture moved to another group of the tree at both places', function (): void {
    [$root, $pictures] = threeAcross();
    $compare = new DrawComparison($root);
    $other = new DrawGroup();
    $other->setMatrix(move(0.0, 30.0));
    $root->attach($other);
    $compare->differences();

    $root->detach($pictures[2]);
    $other->attach($pictures[2]);

    expect($compare->differences())->toBe([[40.0, 0.0, 10.0, 10.0], [40.0, 30.0, 10.0, 10.0]]);
});

it('gives a picture that draws nothing no rect', function (): void {
    $root = new DrawGroup();
    $empty = picture(fn () => null);
    $root->attach($empty);

    $compare = new DrawComparison($root);
    expect($compare->differences())->toBe([]);

    $root->setOpacity(0.5);
    expect($compare->differences())->toBe([]);

    $root->detach($empty);
    expect($compare->differences())->toBe([]);
});

it('does not take a new picture for one that is gone', function (): void {
    $root = new DrawGroup();
    $root->attach(pictureAt(0.0));
    $compare = new DrawComparison($root);
    $compare->differences();

    // The old picture is dropped here, and the comparison still holds it: the new one is another.
    $root->detach($root->children()[0]);
    $root->attach(pictureAt(0.0));

    expect($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0], [0.0, 0.0, 10.0, 10.0]]);
});

it('keeps what each group saw apart', function (): void {
    $root = new DrawGroup();
    $part = new DrawGroup();
    $root->attach($part);
    $root->attach(pictureAt(90.0));
    $part->attach(pictureAt(0.0));

    $compare = new DrawComparison($root);
    $parts = new DrawComparison($part);

    expect($parts->differences())->toBe([[0.0, 0.0, 10.0, 10.0]])
        ->and($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0], [90.0, 0.0, 10.0, 10.0]])
        ->and($parts->differences())->toBe([])
        ->and($compare->differences())->toBe([]);
});

it('refuses a product that is not finite, and keeps what it saw last', function (): void {
    $root = new DrawGroup();
    $inner = new DrawGroup();
    $root->attach($inner);
    $inner->attach(pictureAt(0.0));
    $compare = new DrawComparison($root);
    $compare->differences();

    $root->setMatrix(matrix(1.0e200, 0.0, 0.0, 1.0, 0.0, 0.0));
    $inner->setMatrix(matrix(1.0e200, 0.0, 0.0, 1.0, 0.0, 0.0));

    expect(refusal(fn () => $compare->differences()))->toBe([DRAW_LIST_NOT_FINITE, 'matrix', INF]);

    $root->setMatrix(null);
    $inner->setMatrix(null);

    expect($compare->differences())->toBe([]);
});

it('refuses a picture whose own matrices do not stay finite', function (): void {
    $root = new DrawGroup();
    $root->attach(picture(function (DrawRecording $r): void {
        $r->transform(matrix(1.0e200, 0.0, 0.0, 1.0, 0.0, 0.0));
        $r->transform(matrix(1.0e200, 0.0, 0.0, 1.0, 0.0, 0.0));
        $r->fill(triangle(), red(), 0);
    }));

    $compare = new DrawComparison($root);
    expect(refusal(fn () => $compare->differences()))->toBe([DRAW_LIST_NOT_FINITE, 'matrix', INF]);
});

it('compares many pictures', function (): void {
    $root = new DrawGroup();
    $pictures = [];
    for ($i = 0; $i < 2000; $i++) {
        $pictures[] = $picture = pictureAt($i * 20.0);
        $root->attach($picture);
    }

    $compare = new DrawComparison($root);
    expect($compare->differences())->toHaveCount(2000)
        ->and($compare->differences())->toBe([]);

    $root->detach($pictures[0]);
    $root->attach($pictures[0]);

    expect($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0]]);
});

it('compares clips by their bytes, so -0.0 is not 0.0, held or remembered', function (): void {
    [$root] = threeAcross();
    $compare = new DrawComparison($root);
    $root->setClipPath(path([['M', 0.0, 0.0], ['L', 10.0, 0.0]]));
    $compare->differences();
    $revision = $root->revision();

    $root->setClipPath(path([['M', 0.0, 0.0], ['L', 10.0, 0.0]]));

    expect($root->revision())->toBe($revision);

    $root->setClipPath(path([['M', -0.0, 0.0], ['L', 10.0, 0.0]]));

    // Each picture's entry changed and its box did not: one rect for each of the three.
    expect($root->revision())->toBe($revision + 1)
        ->and($compare->differences())->toBe([[0.0, 0.0, 10.0, 10.0], [20.0, 0.0, 10.0, 10.0], [40.0, 0.0, 10.0, 10.0]]);
});

it('keeps each comparison of one tree apart', function (): void {
    [$root] = threeAcross();
    $first = new DrawComparison($root);
    $second = new DrawComparison($root);
    $first->differences();

    expect($second->differences())->toHaveCount(3);

    $root->attach(pictureAt(60.0));

    expect($first->differences())->toBe([[60.0, 0.0, 10.0, 10.0]])
        ->and($second->differences())->toBe([[60.0, 0.0, 10.0, 10.0]]);
});

it('keeps its tree, and is constructed once', function (): void {
    $comparison = new DrawComparison((function (): DrawGroup {
        $root = new DrawGroup();
        $root->attach(pictureAt());

        return $root;
    })());
    gc_collect_cycles();

    expect($comparison->differences())->toBe([[0.0, 0.0, 10.0, 10.0]])
        ->and(fn () => $comparison->__construct(new DrawGroup()))->toThrow(Error::class, 'A DrawComparison is constructed once.')
        ->and(fn () => clone $comparison)->toThrow(Error::class);
});
