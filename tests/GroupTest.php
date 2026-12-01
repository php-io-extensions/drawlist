<?php

declare(strict_types=1);

it('starts empty, at revision 1, with no matrix, no clip and an opacity of 1', function (): void {
    $group = new DrawGroup();

    expect($group->children())->toBe([])
        ->and($group->revision())->toBe(1)
        ->and($group->holder())->toBeNull()
        ->and($group->matrix())->toBeNull()
        ->and($group->clipPath())->toBeNull()
        ->and($group->opacity())->toBe(1.0)
        ->and((new DrawComparison($group))->differences())->toBe([]);
});

it('holds its children in order and gives back the same objects', function (): void {
    $root = new DrawGroup();
    $picture = pictureAt();
    $inner = new DrawGroup();
    $root->attach($picture);
    $root->attach($inner);

    expect($root->children())->toBe([$picture, $inner])
        ->and($picture->holder())->toBe($root)
        ->and($inner->holder())->toBe($root);
});

it('lets a child go, and says false for one it does not hold', function (): void {
    [$root, $pictures] = threeAcross();
    $before = $root->revision();

    expect($root->detach($pictures[1]))->toBeTrue()
        ->and($root->children())->toBe([$pictures[0], $pictures[2]])
        ->and($pictures[1]->holder())->toBeNull()
        ->and($root->revision())->toBe($before + 1)
        ->and($root->detach($pictures[1]))->toBeFalse()
        ->and($root->revision())->toBe($before + 1)
        ->and((new DrawGroup())->detach($pictures[0]))->toBeFalse()
        ->and($pictures[0]->holder())->toBe($root);
});

it('refuses a child another group holds, and changes nothing', function (): void {
    $one = new DrawGroup();
    $two = new DrawGroup();
    $picture = pictureAt();
    $one->attach($picture);

    expect(refusal(fn () => $two->attach($picture)))->toBe([DRAW_LIST_HELD, 'child', 0.0])
        ->and(refusal(fn () => $one->attach($picture)))->toBe([DRAW_LIST_HELD, 'child', 0.0])
        ->and($two->children())->toBe([])
        ->and($two->revision())->toBe(1)
        ->and($picture->holder())->toBe($one);
});

it('refuses a group under itself', function (): void {
    $outer = new DrawGroup();
    $middle = new DrawGroup();
    $inner = new DrawGroup();
    $outer->attach($middle);
    $middle->attach($inner);

    expect(refusal(fn () => $outer->attach($outer)))->toBe([DRAW_LIST_UNDER_ITSELF, 'child', 0.0])
        ->and(refusal(fn () => $inner->attach($outer)))->toBe([DRAW_LIST_UNDER_ITSELF, 'child', 0.0])
        ->and(refusal(fn () => $inner->attach($middle)))->toBe([DRAW_LIST_UNDER_ITSELF, 'child', 0.0])
        ->and($inner->children())->toBe([]);
});

it('takes only a group or a picture', function (): void {
    expect(fn () => (new DrawGroup())->attach(new stdClass()))->toThrow(TypeError::class)
        ->and(fn () => (new DrawGroup())->detach(triangle()))->toThrow(TypeError::class);
});

it('keeps a child alive, and a child does not keep its group', function (): void {
    $root = new DrawGroup();
    $root->attach(pictureAt(3.0));
    gc_collect_cycles();

    expect($root->children()[0]->box())->toBe([3.0, 0.0, 13.0, 10.0]);

    $child = new DrawGroup();
    $picture = pictureAt();
    $parent = new DrawGroup();
    $parent->attach($child);
    $parent->attach($picture);
    $watch = WeakReference::create($parent);
    unset($parent);

    expect($watch->get())->toBeNull()
        ->and($child->holder())->toBeNull()
        ->and($picture->holder())->toBeNull();

    $root->attach($child);
    $root->attach($picture);

    expect($child->holder())->toBe($root);
});

it('raises the revision of the group and every group above it', function (Closure $change): void {
    $root = new DrawGroup();
    $middle = new DrawGroup();
    $leaf = new DrawGroup();
    $beside = new DrawGroup();
    $root->attach($middle);
    $root->attach($beside);
    $middle->attach($leaf);
    $revisions = fn (): array => [$root->revision(), $middle->revision(), $leaf->revision(), $beside->revision()];
    [$a, $b, $c, $d] = $revisions();

    $change($leaf);

    expect($revisions())->toBe([$a + 1, $b + 1, $c + 1, $d]);
})->with([
    'attach' => [fn (DrawGroup $g) => $g->attach(pictureAt())],
    'matrix' => [fn (DrawGroup $g) => $g->setMatrix(move(1.0, 0.0))],
    'identity matrix, from none' => [fn (DrawGroup $g) => $g->setMatrix(move(0.0, 0.0))],
    'clip' => [fn (DrawGroup $g) => $g->setClipPath(triangle())],
    'empty clip, from none' => [fn (DrawGroup $g) => $g->setClipPath(new DrawPath())],
    'opacity' => [fn (DrawGroup $g) => $g->setOpacity(0.5)],
]);

it('changes nothing when set to what it holds, and keeps what it holds', function (): void {
    $group = new DrawGroup();
    $matrix = matrix(2.0, 0.0, 0.0, 2.0, 5.0, 6.0);
    $group->setMatrix($matrix);
    $group->setClipPath(triangle());
    $clip = $group->clipPath();
    $group->setOpacity(0.25);
    $before = $group->revision();

    $group->setMatrix(matrix(2.0, 0.0, 0.0, 2.0, 5.0, 6.0));
    $group->setClipPath(triangle());
    $group->setClipPath($clip);
    $group->setOpacity(0.25);

    expect($group->revision())->toBe($before)
        ->and($group->matrix())->toBe($matrix)
        ->and($group->clipPath())->toBe($clip)
        ->and($group->opacity())->toBe(0.25);
});

it('keeps its clip as the path was when set', function (): void {
    $path = triangle();
    $group = new DrawGroup();
    $group->setClipPath($path);
    $path->lineTo(500.0, 500.0);

    expect($group->clipPath()->ops())->toBe(corners())
        ->and(fn () => $group->clipPath()->close())->toThrow(Error::class, 'A recorded path does not change.');

    $before = $group->revision();
    $group->setClipPath($path);

    expect($group->revision())->toBe($before + 1);
});

it('changes nothing when it clears what it does not hold', function (): void {
    $group = new DrawGroup();
    $group->setMatrix(null);
    $group->setClipPath(null);
    $group->setOpacity(1.0);

    expect($group->revision())->toBe(1);
});

it('clears a matrix and a clip', function (): void {
    $group = new DrawGroup();
    $group->setMatrix(matrix(2.0, 0.0, 0.0, 2.0, 0.0, 0.0));
    $group->setClipPath(triangle());
    $before = $group->revision();

    $group->setMatrix(null);
    $group->setClipPath(null);

    expect($group->revision())->toBe($before + 2)
        ->and($group->matrix())->toBeNull()
        ->and($group->clipPath())->toBeNull();
});

it('refuses an opacity outside 0 to 1 or not finite', function (): void {
    $group = new DrawGroup();

    expect(refusal(fn () => $group->setOpacity(-0.25)))->toBe([DRAW_LIST_OUT_OF_RANGE, 'opacity', -0.25])
        ->and(refusal(fn () => $group->setOpacity(1.5)))->toBe([DRAW_LIST_OUT_OF_RANGE, 'opacity', 1.5])
        ->and(refusal(fn () => $group->setOpacity(INF)))->toBe([DRAW_LIST_NOT_FINITE, 'opacity', INF])
        ->and(refusal(fn () => $group->setOpacity(NAN))[0])->toBe(DRAW_LIST_NOT_FINITE)
        ->and($group->opacity())->toBe(1.0)
        ->and($group->revision())->toBe(1);
});

it('cannot be cloned', function (): void {
    expect(fn () => clone new DrawGroup())->toThrow(Error::class);
});

it('is collected when a clip it holds reaches back to it', function (): void {
    $make = function (): array {
        $path = new class extends DrawPath {
            public static ?object $to = null;
            public ?object $mine = null;
        };
        $path->moveTo(0.0, 0.0);
        $root = new DrawGroup();
        $inner = new DrawGroup();
        $root->attach($inner);
        $root->setClipPath($path);
        $kept = $root->clipPath();
        $kept->mine = $root;
        $comparison = new DrawComparison($root);
        $comparison->differences();

        return [WeakReference::create($root), WeakReference::create($kept), WeakReference::create($inner)];
    };
    $watched = $make();
    gc_collect_cycles();

    expect(array_map(fn (WeakReference $r) => $r->get(), $watched))->toBe([null, null, null]);
});

it('is collected when an operand of a picture a comparison remembers reaches back to the comparison', function (): void {
    $make = function (): array {
        $paint = new class(0.0, 0.0, 0.0, 1.0) extends DrawSolidPaint {
            public ?object $mine = null;
        };
        $root = new DrawGroup();
        $picture = picture(function (DrawRecording $r) use ($paint): void {
            $r->fill(triangle(), $paint, 0);
        });
        $root->attach($picture);
        $comparison = new DrawComparison($root);
        $comparison->differences();
        $root->detach($picture);
        $paint->mine = $comparison;

        return [WeakReference::create($root), WeakReference::create($picture), WeakReference::create($comparison)];
    };
    $watched = $make();
    gc_collect_cycles();

    expect(array_map(fn (WeakReference $r) => $r->get(), $watched))->toBe([null, null, null]);
});

it('gives back its memory', function (): void {
    $round = function (): void {
        $root = new DrawGroup();
        for ($i = 0; $i < 200; $i++) {
            $inner = new DrawGroup();
            $inner->setMatrix(move((float) $i, 0.0));
            $inner->setClipPath(triangle());
            $inner->attach(pictureAt((float) $i));
            $root->attach($inner);
        }
        $comparison = new DrawComparison($root);
        $comparison->differences();
        $root->detach($root->children()[0]);
        $comparison->differences();
    };
    $round();
    gc_collect_cycles();
    $before = memory_get_usage();
    for ($i = 0; $i < 20; $i++) {
        $round();
    }
    gc_collect_cycles();

    expect(memory_get_usage() - $before)->toBeLessThan(4096);
});
