<?php

declare(strict_types=1);

it('is built a segment at a time, each call giving the path back', function (): void {
    $path = new DrawPath();

    expect($path->ops())->toBe([])
        ->and($path->bounds())->toBeNull()
        ->and([$path->kindsAddress(), $path->kindCount(), $path->numbersAddress(), $path->numberCount()])->toBe([0, 0, 0, 0])
        ->and($path->moveTo(1.0, 2.0)->lineTo(3.0, 4.0)->quadTo(5.0, 6.0, 7.0, 8.0)->cubicTo(9.0, 10.0, 11.0, 12.0, 13.0, 14.0)->close())->toBe($path)
        ->and($path->ops())->toBe([
            ['M', 1.0, 2.0],
            ['L', 3.0, 4.0],
            ['Q', 5.0, 6.0, 7.0, 8.0],
            ['C', 9.0, 10.0, 11.0, 12.0, 13.0, 14.0],
            ['Z'],
        ]);
});

it('counts a kind for each segment and every number, in two blocks at two addresses', function (): void {
    $path = (new DrawPath())->moveTo(1.0, 2.0)->lineTo(3.0, 4.0)->quadTo(5.0, 6.0, 7.0, 8.0)->cubicTo(9.0, 10.0, 11.0, 12.0, 0.1, -0.0)->close();

    expect([$path->kindCount(), $path->numberCount()])->toBe([5, 14])
        ->and($path->kindsAddress())->not->toBe(0)
        ->and($path->numbersAddress())->not->toBe(0)
        ->and($path->numbersAddress())->not->toBe($path->kindsAddress())
        ->and($path->ops())->toBe([['M', 1.0, 2.0], ['L', 3.0, 4.0], ['Q', 5.0, 6.0, 7.0, 8.0], ['C', 9.0, 10.0, 11.0, 12.0, 0.1, -0.0], ['Z']]);
});

it('gives the blocks of a path of one move', function (): void {
    $path = (new DrawPath())->moveTo(1.0, 2.0);

    expect($path->numbersAddress())->not->toBe(0)
        ->and([$path->kindCount(), $path->numberCount()])->toBe([1, 2])
        ->and($path->ops())->toBe([['M', 1.0, 2.0]]);
});

it('keeps a recorded copy\'s blocks where they are while the path it was made from grows', function (): void {
    $path = (new DrawPath())->moveTo(1.0, 1.0)->lineTo(2.0, 2.0);
    $group = new DrawGroup();
    $group->setClipPath($path);
    $kept = $group->clipPath();
    $at = [$kept->kindsAddress(), $kept->numbersAddress()];
    for ($i = 0; $i < 100; $i++) {
        $path->lineTo((float) $i, 0.0);
    }

    expect([$kept->kindsAddress(), $kept->numbersAddress()])->toBe($at)
        ->and([$kept->recorded(), $path->recorded()])->toBe([true, false])
        ->and([$kept->kindCount(), $kept->numberCount()])->toBe([2, 4])
        ->and($kept->ops())->toBe([['M', 1.0, 1.0], ['L', 2.0, 2.0]])
        ->and($path->kindCount())->toBe(102);
});

it('starts a new subpath at the closed one\'s start for a segment after a close', function (Closure $segment, array $added): void {
    $path = (new DrawPath())->moveTo(1.0, 2.0)->lineTo(3.0, 4.0)->close();
    $segment($path);

    expect(array_slice($path->ops(), 3))->toBe([['M', 1.0, 2.0], $added]);
})->with([
    'a line' => [fn (DrawPath $p) => $p->lineTo(5.0, 6.0), ['L', 5.0, 6.0]],
    'a quadratic' => [fn (DrawPath $p) => $p->quadTo(5.0, 6.0, 7.0, 8.0), ['Q', 5.0, 6.0, 7.0, 8.0]],
    'a cubic' => [fn (DrawPath $p) => $p->cubicTo(1.0, 1.0, 2.0, 2.0, 3.0, 3.0), ['C', 1.0, 1.0, 2.0, 2.0, 3.0, 3.0]],
]);

it('takes a moveTo() after a close as it is', function (): void {
    $path = (new DrawPath())->moveTo(0.0, 0.0)->close()->moveTo(9.0, 9.0)->lineTo(1.0, 1.0);

    expect($path->ops())->toBe([['M', 0.0, 0.0], ['Z'], ['M', 9.0, 9.0], ['L', 1.0, 1.0]]);
});

it('closes nothing when no subpath is open', function (): void {
    expect((new DrawPath())->close()->ops())->toBe([])
        ->and((new DrawPath())->moveTo(0.0, 0.0)->close()->close()->ops())->toBe([['M', 0.0, 0.0], ['Z']]);
});

it('refuses a segment before any moveTo()', function (string $method, array $numbers): void {
    $path = new DrawPath();

    expect(refusal(fn () => $path->$method(...$numbers)))->toBe([DRAW_LIST_NO_START, $method, 0.0])
        ->and(fn () => $path->$method(...$numbers))->toThrow(DrawListException::class, 'A path starts with moveTo().')
        ->and($path->ops())->toBe([]);
})->with([['lineTo', [1.0, 1.0]], ['quadTo', [1.0, 1.0, 2.0, 2.0]], ['cubicTo', [1.0, 1.0, 2.0, 2.0, 3.0, 3.0]]]);

it('refuses a number that is not finite, under its name, before anything else, and adds nothing', function (): void {
    $path = (new DrawPath())->moveTo(0.0, 0.0);

    expect(refusal(fn () => $path->moveTo(INF, 0.0)))->toBe([DRAW_LIST_NOT_FINITE, 'x', INF])
        ->and(refusal(fn () => $path->lineTo(0.0, -INF)))->toBe([DRAW_LIST_NOT_FINITE, 'y', -INF])
        ->and(refusal(fn () => $path->quadTo(0.0, INF, 0.0, 0.0)))->toBe([DRAW_LIST_NOT_FINITE, 'cy', INF])
        ->and(refusal(fn () => $path->cubicTo(0.0, 0.0, 0.0, 0.0, NAN, 0.0))[1])->toBe('x')
        ->and(refusal(fn () => (new DrawPath())->lineTo(INF, 0.0))[0])->toBe(DRAW_LIST_NOT_FINITE)
        ->and(fn () => $path->lineTo(INF, 0.0))->toThrow(InvalidArgumentException::class, 'A path takes finite numbers.')
        ->and($path->ops())->toBe([['M', 0.0, 0.0]]);
});

it('boxes its points and control points as segments are added', function (): void {
    $path = (new DrawPath())->moveTo(3.0, 4.0);

    expect($path->bounds())->toBe([3.0, 4.0, 3.0, 4.0]);

    $path->cubicTo(-5.0, 50.0, 25.0, 40.0, 20.0, -2.0);

    expect($path->bounds())->toBe([-5.0, -2.0, 25.0, 50.0]);
});

it('answers the rectangle of one closed axis-aligned rectangle, in either winding', function (array $segments): void {
    expect(path($segments)->rect())->toBe([2.0, 3.0, 12.0, 8.0]);
})->with([
    'clockwise, three lines' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0]]],
    'clockwise, three lines and a close' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['Z']]],
    'clockwise, four lines' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['L', 2.0, 3.0]]],
    'clockwise, four lines and a close' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['L', 2.0, 3.0], ['Z']]],
    'counterclockwise, three lines' => [[['M', 2.0, 3.0], ['L', 2.0, 8.0], ['L', 12.0, 8.0], ['L', 12.0, 3.0]]],
    'counterclockwise, three lines and a close' => [[['M', 2.0, 3.0], ['L', 2.0, 8.0], ['L', 12.0, 8.0], ['L', 12.0, 3.0], ['Z']]],
    'counterclockwise, four lines' => [[['M', 2.0, 3.0], ['L', 2.0, 8.0], ['L', 12.0, 8.0], ['L', 12.0, 3.0], ['L', 2.0, 3.0]]],
    'counterclockwise from the far corner, four lines and a close' => [[['M', 12.0, 8.0], ['L', 12.0, 3.0], ['L', 2.0, 3.0], ['L', 2.0, 8.0], ['L', 12.0, 8.0], ['Z']]],
]);

it('answers no rectangle for any other path', function (array $segments): void {
    expect(path($segments)->rect())->toBeNull();
})->with([
    'no segment' => [[]],
    'a diamond in the same box' => [[['M', 7.0, 3.0], ['L', 12.0, 5.5], ['L', 7.0, 8.0], ['L', 2.0, 5.5], ['Z']]],
    'two lines' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['Z']]],
    'a fourth line that does not return' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['L', 2.0, 4.0]]],
    'five lines' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['L', 2.0, 3.0], ['L', 12.0, 3.0]]],
    'a curve for a side' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['Q', 7.0, 8.0, 2.0, 8.0], ['Z']]],
    'a cubic after the rectangle' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['C', 2.0, 7.0, 2.0, 4.0, 2.0, 3.0]]],
    'a second subpath' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 2.0, 8.0], ['Z'], ['M', 20.0, 20.0]]],
    'a side along the one before it' => [[['M', 2.0, 3.0], ['L', 7.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['Z']]],
    'a side without length' => [[['M', 2.0, 3.0], ['L', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['Z']]],
    'a fourth corner off the upright' => [[['M', 2.0, 3.0], ['L', 12.0, 3.0], ['L', 12.0, 8.0], ['L', 3.0, 8.0], ['Z']]],
]);

it('keeps a long path whole, past the room it starts with', function (): void {
    $path = (new DrawPath())->moveTo(0.0, 0.0);
    for ($i = 1; $i <= 2000; $i++) {
        $path->cubicTo($i, 1.0, $i, 2.0, $i, 3.0);
    }

    expect([$path->kindCount(), $path->numberCount()])->toBe([2001, 2 + 2000 * 6])
        ->and($path->ops()[2000])->toBe(['C', 2000.0, 1.0, 2000.0, 2.0, 2000.0, 3.0])
        ->and($path->bounds())->toBe([0.0, 0.0, 2000.0, 3.0]);
});

it('reads back every number exactly', function (): void {
    $path = (new DrawPath())->moveTo(0.1, 1.0e300)->lineTo(-1.0e-300, 1 / 3);

    expect($path->ops())->toBe([['M', 0.1, 1.0e300], ['L', -1.0e-300, 1 / 3]]);
});

it('is empty when it is new, and takes no list of segments', function (): void {
    expect((new ReflectionClass(DrawPath::class))->getConstructor())->toBeNull()
        ->and((new DrawPath())->ops())->toBe([]);
});

it('cannot be cloned or serialized', function (): void {
    expect(fn () => clone triangle())->toThrow(Error::class)
        ->and(fn () => serialize(triangle()))->toThrow(Exception::class);
});

it('keeps a recording\'s copy as the path was, and that copy does not change', function (): void {
    $path = (new DrawPath())->moveTo(0.0, 0.0)->lineTo(10.0, 10.0);
    $recording = new DrawRecording();
    $recording->fill($path, red(), DRAW_FILL_NON_ZERO);
    $recording->clip($path);
    $path->lineTo(500.0, 500.0);
    $recording->fill($path, red(), DRAW_FILL_NON_ZERO);
    $writer = new Writer();
    (new DrawPicture($recording))->replay($writer);
    [$first, $clip, $second] = [$writer->log[0][1], $writer->log[1][1], $writer->log[2][1]];

    expect($first)->not->toBe($path)
        ->and($clip)->toBe($first)
        ->and($second)->not->toBe($first)
        ->and($first->ops())->toBe([['M', 0.0, 0.0], ['L', 10.0, 10.0]])
        ->and($first->bounds())->toBe([0.0, 0.0, 10.0, 10.0])
        ->and($second->ops())->toHaveCount(3);

    foreach (['moveTo' => [1.0, 1.0], 'lineTo' => [1.0, 1.0], 'quadTo' => [1.0, 1.0, 1.0, 1.0], 'cubicTo' => [1.0, 1.0, 1.0, 1.0, 1.0, 1.0], 'close' => []] as $method => $numbers) {
        expect(fn () => $first->$method(...$numbers))->toThrow(Error::class, 'A recorded path does not change.');
    }
});

it('keeps one copy for a path until it is added to, and a copy for its own', function (): void {
    $path = triangle();
    $recording = new DrawRecording();
    $recording->fill($path, red(), 0);
    $path->close();
    $recording->fill($path, red(), 0);
    $writer = new Writer();
    (new DrawPicture($recording))->replay($writer);
    $kept = $writer->log[0][1];

    expect($writer->log[1][1])->toBe($kept);

    $again = new DrawRecording();
    $again->fill($kept, red(), 0);
    $second = new Writer();
    (new DrawPicture($again))->replay($second);

    expect($second->log[0][1])->toBe($kept);
});

it('keeps a copy of the path\'s own class, made without its constructor, with its declared properties', function (): void {
    $path = new class extends DrawPath {
        public static int $constructed = 0;
        public int $owner = 0;
        public string $name = 'default';
        private array $notes = [];
        public readonly string $once;
        public int $never;

        public function __construct()
        {
            static::$constructed++;
        }

        public function note(string $note): void
        {
            $this->notes[] = $note;
        }

        public function notes(): array
        {
            return $this->notes;
        }

        public function mark(string $mark): void
        {
            $this->once = $mark;
        }
    };
    $path->owner = 7;
    $path->name = 'changed';
    $path->note('first');
    $path->mark('marked');
    $path->moveTo(0.0, 0.0)->lineTo(1.0, 1.0);
    $group = new DrawGroup();
    $group->setClipPath($path);
    $kept = $group->clipPath();
    $path->owner = 8;
    $path->note('second');

    expect($kept)->toBeInstanceOf($path::class)
        ->and($kept)->not->toBe($path)
        ->and($path::$constructed)->toBe(1)
        ->and($kept->ops())->toBe($path->ops())
        ->and([$kept->owner, $kept->name, $kept->notes(), $kept->once])->toBe([7, 'changed', ['first'], 'marked'])
        ->and((new ReflectionProperty($kept, 'never'))->isInitialized($kept))->toBeFalse()
        ->and(fn () => $kept->mark('again'))->toThrow(Error::class);
});

it('copies the value of a property that is a reference, not the reference', function (): void {
    $path = new class extends DrawPath {
        public int $owner = 0;
    };
    $owner = &$path->owner;
    $owner = 3;
    $path->moveTo(0.0, 0.0);
    $recording = new DrawRecording();
    $recording->clip($path);
    $owner = 4;
    $writer = new Writer();
    (new DrawPicture($recording))->replay($writer);

    expect($writer->log[0][1]->owner)->toBe(3)
        ->and($path->owner)->toBe(4);
});

it('is collected when a path\'s own property reaches back to it', function (): void {
    $make = function (): array {
        $path = new class extends DrawPath {
            public ?object $mine = null;
        };
        $path->moveTo(0.0, 0.0);
        $recording = new DrawRecording();
        $recording->fill($path, red(), 0);
        $path->mine = $recording;

        return [WeakReference::create($path), WeakReference::create($recording)];
    };
    $watched = $make();
    gc_collect_cycles();

    expect(array_map(fn (WeakReference $r) => $r->get(), $watched))->toBe([null, null]);
});

it('is collected when a property its copy was given reaches back to the path', function (): void {
    $make = function (): array {
        $path = new class extends DrawPath {
            public ?array $mine = null;
        };
        $path->moveTo(0.0, 0.0);
        $recording = new DrawRecording();
        $path->mine = [$path, $recording];
        $recording->clip($path);

        return [WeakReference::create($path), WeakReference::create($recording)];
    };
    $watched = $make();
    gc_collect_cycles();

    expect(array_map(fn (WeakReference $r) => $r->get(), $watched))->toBe([null, null]);
});

it('asks a copy\'s refuseChange() when a segment is added to it, which a subclass may answer with its own', function (string $method, array $numbers): void {
    $path = new class extends DrawPath {
        protected function refuseChange(): never
        {
            throw new DomainException('mine');
        }
    };
    $path->moveTo(0.0, 0.0)->lineTo(1.0, 1.0);
    $group = new DrawGroup();
    $group->setClipPath($path);
    $kept = $group->clipPath();

    expect(fn () => $kept->$method(...$numbers))->toThrow(DomainException::class, 'mine')
        ->and($kept->ops())->toBe([['M', 0.0, 0.0], ['L', 1.0, 1.0]])
        ->and($path->$method(...$numbers))->toBe($path);
})->with([
    ['moveTo', [1.0, 1.0]], ['lineTo', [1.0, 1.0]], ['quadTo', [1.0, 1.0, 2.0, 2.0]],
    ['cubicTo', [1.0, 1.0, 2.0, 2.0, 3.0, 3.0]], ['close', []],
]);

it('asks before it looks at the numbers', function (): void {
    $group = new DrawGroup();
    $group->setClipPath(triangle());

    expect(fn () => $group->clipPath()->lineTo(INF, NAN))->toThrow(Error::class, 'A recorded path does not change.');
});

it('throws its own Error, and adds nothing, when a refuseChange() returns', function (): void {
    $path = new class extends DrawPath {
        public static int $asked = 0;

        protected function refuseChange(): void
        {
            static::$asked++;
        }
    };
    $path->moveTo(0.0, 0.0);
    $group = new DrawGroup();
    $group->setClipPath($path);
    $kept = $group->clipPath();

    expect(fn () => $kept->lineTo(1.0, 1.0))->toThrow(Error::class, 'A recorded path does not change.')
        ->and($path::$asked)->toBe(1)
        ->and($kept->ops())->toBe([['M', 0.0, 0.0]]);
});

it('has a refuseChange() that only a subclass reaches, and does not ask a path that is no copy', function (): void {
    $method = new ReflectionMethod(DrawPath::class, 'refuseChange');

    expect($method->isProtected())->toBeTrue()
        ->and(fn () => triangle()->refuseChange())->toThrow(Error::class, 'Call to protected method DrawPath::refuseChange()');
});

it('holds up when a refuseChange() lets the copy and its owners go', function (): void {
    $make = function (): DrawPath {
        $path = new class extends DrawPath {
            public static ?DrawGroup $group = null;

            protected function refuseChange(): never
            {
                static::$group?->setClipPath(null);
                static::$group = null;
                gc_collect_cycles();

                throw new DomainException('gone');
            }
        };
        $path->moveTo(0.0, 0.0);
        $path::$group = new DrawGroup();
        $path::$group->setClipPath($path);

        return $path::$group->clipPath();
    };
    $kept = $make();

    expect(fn () => $kept->lineTo(1.0, 1.0))->toThrow(DomainException::class, 'gone')
        ->and($kept->ops())->toBe([['M', 0.0, 0.0]]);
});
