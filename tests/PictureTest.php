<?php

declare(strict_types=1);

it('plays its calls in order with the very operands it keeps', function (): void {
    $path = triangle();
    $paint = red();
    $style = stroke();
    $matrix = move(3.0, 4.0);
    $recording = new DrawRecording();
    $recording->save();
    $recording->transform($matrix);
    $recording->clip($path);
    $recording->fill($path, $paint, DRAW_FILL_EVEN_ODD);
    $recording->stroke($path, $paint, $style);
    $recording->restore();
    $picture = new DrawPicture($recording);
    $writer = new Writer();

    $picture->replay($writer);
    $kept = $writer->log[2][1];

    expect($kept->ops())->toBe($path->ops())
        ->and($writer->log)->toBe([
            ['save'],
            ['transform', $matrix],
            ['clip', $kept],
            ['fill', $kept, $paint, DRAW_FILL_EVEN_ODD],
            ['stroke', $kept, $paint, $style],
            ['restore'],
        ]);
});

it('hands on the same operands every time', function (): void {
    $picture = pictureAt(1.0);
    $first = new Writer();
    $second = new Writer();
    $picture->replay($first);
    $picture->replay($second);

    expect($second->log)->toBe($first->log)->toHaveCount(1);
});

it('gives fill() the value for the rule each fill was recorded with, and keeps neither', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->fill(triangle(), red(), DRAW_FILL_EVEN_ODD);
        $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO);
    });
    $writer = new Writer();
    $picture->replay($writer);

    expect([$writer->log[0][3], $writer->log[1][3]])->toBe([DRAW_FILL_EVEN_ODD, DRAW_FILL_NON_ZERO]);

    $nonZero = new stdClass();
    $evenOdd = new stdClass();
    $watch = [WeakReference::create($nonZero), WeakReference::create($evenOdd)];
    $writer = new Writer();
    $picture->replay($writer, $nonZero, $evenOdd);

    expect($writer->log[0][3])->toBe($evenOdd)
        ->and($writer->log[1][3])->toBe($nonZero);

    unset($writer, $nonZero, $evenOdd);

    expect(array_map(fn (WeakReference $r) => $r->get(), $watch))->toBe([null, null]);
});

it('refuses a fill rule that is no constant, and records nothing', function (): void {
    $recording = new DrawRecording();

    expect(refusal(fn () => $recording->fill(triangle(), red(), 2)))->toBe([DRAW_LIST_OUT_OF_RANGE, 'rule', 2.0]);

    $writer = new Writer();
    (new DrawPicture($recording))->replay($writer);

    expect($writer->log)->toBe([]);
});

it('takes only its own operands', function (): void {
    $recording = new DrawRecording();

    expect(fn () => $recording->fill(triangle(), new stdClass(), 0))->toThrow(TypeError::class, 'must be of type DrawSolidPaint|DrawGradientPaint, stdClass given')
        ->and(fn () => $recording->fill(corners(), red(), 0))->toThrow(TypeError::class, 'must be of type DrawPath, array given')
        ->and(fn () => $recording->stroke(corners(), red(), stroke()))->toThrow(TypeError::class, 'must be of type DrawPath, array given')
        ->and(fn () => $recording->clip(corners()))->toThrow(TypeError::class, 'must be of type DrawPath, array given')
        ->and(fn () => $recording->clip(new stdClass()))->toThrow(TypeError::class)
        ->and(fn () => $recording->stroke(triangle(), red(), new stdClass()))->toThrow(TypeError::class)
        ->and(fn () => $recording->transform(new stdClass()))->toThrow(TypeError::class);
});

it('keeps its operands alive after the caller lets them go', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->fill(triangle(), new DrawSolidPaint(0.5, 0.5, 0.5, 1.0), 0);
    });
    gc_collect_cycles();
    $writer = new Writer();
    $picture->replay($writer);

    expect($writer->log[0][1]->bounds())->toBe([0.0, 0.0, 10.0, 10.0])
        ->and($writer->log[0][2]->components())->toBe([0.5, 0.5, 0.5, 1.0]);
});

it('replays onto an object that answers through __call', function (): void {
    $onto = new class {
        public array $names = [];

        public function __call(string $name, array $arguments): void
        {
            $this->names[] = [$name, count($arguments)];
        }
    };
    picture(function (DrawRecording $r): void {
        $r->save();
        $r->fill(triangle(), red(), 0);
        $r->restore();
    })->replay($onto);

    expect($onto->names)->toBe([['save', 0], ['fill', 3], ['restore', 0]]);
});

it('looks a reader\'s method up once and calls it for every call', function (): void {
    $onto = new class {
        public int $calls = 0;

        public function __call(string $name, array $arguments): void
        {
            $this->calls++;
        }
    };
    picture(function (DrawRecording $r): void {
        for ($i = 0; $i < 500; $i++) {
            $r->save();
            $r->restore();
        }
    })->replay($onto);

    expect($onto->calls)->toBe(1000);
});

it('is an Error to replay onto an object with no method for a call', function (): void {
    expect(fn () => pictureAt()->replay(new stdClass()))->toThrow(Error::class, 'Call to undefined method stdClass::fill()');
});

it('does not call a private method', function (): void {
    $onto = new class {
        private function fill(): void {}
    };

    expect(fn () => pictureAt()->replay($onto))->toThrow(Error::class);
});

it('stops at what a method throws', function (): void {
    $onto = new class extends Writer {
        public function save(): void
        {
            throw new DomainException('stop');
        }
    };
    $picture = picture(function (DrawRecording $r): void {
        $r->fill(triangle(), red(), 0);
        $r->save();
        $r->restore();
    });

    expect(fn () => $picture->replay($onto))->toThrow(DomainException::class, 'stop')
        ->and($onto->log)->toHaveCount(1);
});

it('records a restore() as it comes and the picture refuses the unpaired recording', function (array $calls, string $what): void {
    $recording = new DrawRecording();
    foreach ($calls as $call) {
        $recording->$call();
    }

    expect(refusal(fn () => new DrawPicture($recording)))->toBe([DRAW_LIST_UNPAIRED, $what, 0.0]);
})->with([
    'a save left open' => [['save', 'save', 'restore'], 'save'],
    'a restore too many' => [['save', 'restore', 'restore'], 'restore'],
    'a restore before its save' => [['restore', 'save'], 'restore'],
]);

it('keeps the calls of a recording it refused', function (): void {
    $recording = new DrawRecording();
    $recording->save();
    expect(refusal(fn () => new DrawPicture($recording)))->not->toBeNull();

    $recording->restore();
    $writer = new Writer();
    (new DrawPicture($recording))->replay($writer);

    expect($writer->log)->toBe([['save'], ['restore']]);
});

it('is an Error to use a spent recording', function (Closure $use): void {
    $recording = new DrawRecording();
    new DrawPicture($recording);

    expect(fn () => $use($recording))->toThrow(Error::class, 'A DrawRecording is spent once a DrawPicture has taken its calls.');
})->with([
    'fill' => [fn (DrawRecording $r) => $r->fill(triangle(), red(), 0)],
    'stroke' => [fn (DrawRecording $r) => $r->stroke(triangle(), red(), stroke())],
    'save' => [fn (DrawRecording $r) => $r->save()],
    'restore' => [fn (DrawRecording $r) => $r->restore()],
    'transform' => [fn (DrawRecording $r) => $r->transform(matrix())],
    'clip' => [fn (DrawRecording $r) => $r->clip(triangle())],
    'another picture' => [fn (DrawRecording $r) => new DrawPicture($r)],
]);

it('boxes a fill by its path', function (): void {
    expect(pictureAt(5.0, 7.0)->box())->toBe([5.0, 7.0, 15.0, 17.0]);
});

it('has no box when nothing it draws has a point', function (): void {
    expect(picture(fn () => null)->box())->toBeNull()
        ->and(picture(function (DrawRecording $r): void {
            $r->clip(triangle());
            $r->fill(new DrawPath(), red(), 0);
        })->box())->toBeNull();
});

it('grows a stroke by its style\'s reach before the matrix', function (): void {
    // The box (0,0)-(10,10) grown by 2 is (-2,-2)-(12,12); scaled by 3 and moved by (100, 0).
    $picture = picture(function (DrawRecording $r): void {
        $r->transform(matrix(3.0, 0.0, 0.0, 3.0, 100.0, 0.0));
        $r->stroke(triangle(), red(), stroke(1.0, 2.0));
    });

    expect($picture->box())->toBe([94.0, -6.0, 136.0, 36.0]);
});

it('puts a point through a later matrix first', function (): void {
    // Move by (100, 0), then scale by 2 inside it: (10, 10) goes to (20, 20) and then to (120, 20).
    $picture = picture(function (DrawRecording $r): void {
        $r->transform(move(100.0, 0.0));
        $r->transform(matrix(2.0, 0.0, 0.0, 2.0));
        $r->fill(triangle(), red(), 0);
    });

    expect($picture->box())->toBe([100.0, 0.0, 120.0, 20.0]);
});

it('holds the four corners of a turned box', function (): void {
    // A quarter turn with whole numbers: x' = -y, y' = x.
    $picture = picture(function (DrawRecording $r): void {
        $r->transform(matrix(0.0, 1.0, -1.0, 0.0));
        $r->fill(triangle(), red(), 0);
    });

    expect($picture->box())->toBe([-10.0, 0.0, 0.0, 10.0]);
});

it('brings the matrix back at restore, through nesting', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->transform(move(50.0, 0.0));
        $r->save();
        $r->transform(move(0.0, 100.0));
        for ($i = 0; $i < 9; $i++) {
            $r->save();
        }
        $r->fill(triangle(), red(), 0);
        for ($i = 0; $i < 9; $i++) {
            $r->restore();
        }
        $r->restore();
        $r->fill(triangle(), red(), 0);
    });

    expect($picture->box())->toBe([50.0, 0.0, 60.0, 110.0]);
});

it('refuses a product of matrices that is not finite when the box is asked for, and still replays', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->transform(matrix(1.0e200));
        $r->transform(matrix(1.0e200));
        $r->fill(triangle(), red(), 0);
    });
    $writer = new Writer();
    $picture->replay($writer);

    expect($writer->log)->toHaveCount(3)
        ->and(refusal(fn () => $picture->box()))->toBe([DRAW_LIST_NOT_FINITE, 'matrix', INF])
        ->and(refusal(fn () => $picture->box()))->not->toBeNull();
});

it('is constructed once, from a recording, and cannot be cloned', function (): void {
    $picture = pictureAt();

    expect(fn () => $picture->__construct(new DrawRecording()))->toThrow(Error::class, 'A DrawPicture is constructed once.')
        ->and($picture->box())->toBe([0.0, 0.0, 10.0, 10.0])
        ->and(fn () => new DrawPicture())->toThrow(ArgumentCountError::class)
        ->and(fn () => clone pictureAt())->toThrow(Error::class)
        ->and(fn () => clone new DrawRecording())->toThrow(Error::class);
});

it('records many calls', function (): void {
    $moves = [];
    $picture = picture(function (DrawRecording $r) use (&$moves): void {
        for ($i = 0; $i < 3000; $i++) {
            $r->save();
            $r->transform($moves[] = move((float) $i, 0.0));
            $r->fill(triangle(), red(), $i % 2);
            $r->restore();
        }
    });
    $writer = new Writer();
    $picture->replay($writer);

    expect($writer->log)->toHaveCount(12000)
        ->and($writer->log[11997][1])->toBe($moves[2999])
        ->and($writer->log[11998][3])->toBe(DRAW_FILL_EVEN_ODD)
        ->and($picture->box())->toBe([0.0, 0.0, 3009.0, 10.0]);
});
