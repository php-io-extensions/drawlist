<?php

declare(strict_types=1);

function glyphRun(?array $ink = [2.0, -3.0, 12.0, 5.0]): DrawGlyphRun
{
    return new DrawGlyphRun($ink);
}

it('keeps the ink box it is constructed with, or none', function (): void {
    expect(glyphRun([1, 2.5, 30, 12])->ink())->toBe([1.0, 2.5, 30.0, 12.0])
        ->and(glyphRun([5.0, 5.0, 5.0, 5.0])->ink())->toBe([5.0, 5.0, 5.0, 5.0])
        ->and(glyphRun(null)->ink())->toBeNull();
});

it('refuses an ink box it cannot keep', function (array $ink, array $refused): void {
    expect(refusal(fn () => glyphRun($ink)))->toBe($refused);
})->with([
    'three numbers' => [[0.0, 0.0, 1.0], [DRAW_LIST_BAD_LIST, 'ink', 0.0]],
    'a string' => [[0.0, 'a', 1.0, 1.0], [DRAW_LIST_BAD_LIST, 'ink', 0.0]],
    'not finite' => [[0.0, 0.0, INF, 1.0], [DRAW_LIST_NOT_FINITE, 'ink', INF]],
    'x1 under x0' => [[10.0, 0.0, 5.0, 1.0], [DRAW_LIST_OUT_OF_RANGE, 'ink', 5.0]],
    'y1 under y0' => [[0.0, 10.0, 1.0, 5.0], [DRAW_LIST_OUT_OF_RANGE, 'ink', 5.0]],
]);

it('is constructed once and cannot be cloned', function (): void {
    $run = glyphRun();

    expect(fn () => $run->__construct([0.0, 0.0, 1.0, 1.0]))->toThrow(Error::class, 'A DrawGlyphRun is constructed once.')
        ->and($run->ink())->toBe([2.0, -3.0, 12.0, 5.0])
        ->and(fn () => clone $run)->toThrow(Error::class);
});

it('replays a run with its paint in recorded order, as the objects given', function (): void {
    $run = glyphRun();
    $paint = red();
    $gradient = new DrawGradientPaint(DRAW_GRADIENT_LINEAR, [0.0, 0.0, 1.0, 0.0], [[0.0, 0.0, 0.0, 0.0, 1.0]], DRAW_SPREAD_PAD);
    $picture = picture(function (DrawRecording $r) use ($run, $paint, $gradient): void {
        $r->save();
        $r->glyphs($run, $paint);
        $r->restore();
        $r->glyphs($run, $gradient);
    });
    $writer = new Writer();
    $picture->replay($writer);

    expect(array_column($writer->log, 0))->toBe(['save', 'glyphs', 'restore', 'glyphs'])
        ->and($writer->log[1][1])->toBe($run)
        ->and($writer->log[1][2])->toBe($paint)
        ->and($writer->log[3][1])->toBe($run)
        ->and($writer->log[3][2])->toBe($gradient);
});

it('hands back a subclass\'s run as the object given', function (): void {
    $run = new class([0.0, 0.0, 4.0, 4.0]) extends DrawGlyphRun {
        public string $held = 'kept';
    };
    $writer = new Writer();
    picture(fn (DrawRecording $r) => $r->glyphs($run, red()))->replay($writer);

    expect($writer->log[0][1])->toBe($run)
        ->and($writer->log[0][1]->held)->toBe('kept');
});

it('refuses a run a subclass never constructed, a paint that is not one, and a spent recording', function (): void {
    $unmade = new class extends DrawGlyphRun {
        public function __construct() {}
    };
    $recording = new DrawRecording();
    $spent = new DrawRecording();
    new DrawPicture($spent);

    expect(fn () => $recording->glyphs($unmade, red()))->toThrow(Error::class, 'was never constructed.')
        ->and(fn () => $recording->glyphs(glyphRun(), stroke()))->toThrow(TypeError::class)
        ->and(fn () => $spent->glyphs(glyphRun(), red()))->toThrow(Error::class);
});

it('boxes a run by its ink through the current matrix', function (): void {
    // The ink (2, -3)-(12, 5) moved by (100, 50) is (102, 47)-(112, 55).
    $moved = picture(function (DrawRecording $r): void {
        $r->transform(move(100.0, 50.0));
        $r->glyphs(glyphRun(), red());
    });
    // A quarter turn, x' = -y, y' = x: the corners go to (3, 2), (3, 12), (-5, 12) and (-5, 2).
    $turned = picture(function (DrawRecording $r): void {
        $r->transform(matrix(0.0, 1.0, -1.0, 0.0));
        $r->glyphs(glyphRun(), red());
    });

    expect($moved->box())->toBe([102.0, 47.0, 112.0, 55.0])
        ->and($turned->box())->toBe([-5.0, 2.0, 3.0, 12.0]);
});

it('joins a run\'s ink with a fill, and brings the matrix back at restore', function (): void {
    // The triangle's (0, 0)-(10, 10) joined with the ink (2, -3)-(12, 5) is (0, -3)-(12, 10).
    $joined = picture(function (DrawRecording $r): void {
        $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO);
        $r->glyphs(glyphRun(), red());
    });
    // Moved by (50, 0) and scaled by 2, (0, 0)-(4, 4) is (50, 0)-(58, 8); after restore, only moved: (50, 0)-(54, 4).
    $restored = picture(function (DrawRecording $r): void {
        $r->transform(move(50.0, 0.0));
        $r->save();
        $r->transform(matrix(2.0, 0.0, 0.0, 2.0));
        $r->glyphs(glyphRun([0.0, 0.0, 4.0, 4.0]), red());
        $r->restore();
        $r->glyphs(glyphRun([0.0, 0.0, 4.0, 4.0]), red());
    });

    expect($joined->box())->toBe([0.0, -3.0, 12.0, 10.0])
        ->and($restored->box())->toBe([50.0, 0.0, 58.0, 8.0]);
});

it('adds nothing to the box for a run with no ink', function (): void {
    expect(picture(fn (DrawRecording $r) => $r->glyphs(glyphRun(null), red()))->box())->toBeNull()
        ->and(picture(function (DrawRecording $r): void {
            $r->glyphs(glyphRun(null), red());
            $r->fill(triangle(5.0, 7.0), red(), DRAW_FILL_NON_ZERO);
        })->box())->toBe([5.0, 7.0, 15.0, 17.0]);
});

it('compares a picture of a run by its ink box, and reports nothing for one with no ink', function (): void {
    $root = new DrawGroup();
    $moving = new DrawGroup();
    $root->attach($moving);
    $moving->attach(picture(fn (DrawRecording $r) => $r->glyphs(glyphRun([0.0, 0.0, 30.0, 10.0]), red())));
    $root->attach(picture(fn (DrawRecording $r) => $r->glyphs(glyphRun(null), red())));
    $compare = new DrawComparison($root);

    expect($compare->differences())->toBe([[0.0, 0.0, 30.0, 10.0]]);

    $moving->setMatrix(move(0.0, 20.0));

    expect($compare->differences())->toBe([[0.0, 0.0, 30.0, 10.0], [0.0, 20.0, 30.0, 10.0]]);
});

it('passes every glyphs call over when told to, and looks up no glyphs()', function (): void {
    $plain = new class {
        /** @var list<string> */
        public array $log = [];

        public function fill(DrawPath $path, object $paint, mixed $rule): void
        {
            $this->log[] = 'fill';
        }

        public function save(): void
        {
            $this->log[] = 'save';
        }

        public function restore(): void
        {
            $this->log[] = 'restore';
        }

        public function transform(DrawMatrix $matrix): void
        {
            $this->log[] = 'transform';
        }
    };
    $picture = picture(function (DrawRecording $r): void {
        $r->save();
        $r->glyphs(glyphRun(), red());
        $r->transform(move(1.0, 1.0));
        $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO);
        $r->glyphs(glyphRun(), red());
        $r->restore();
    });

    $picture->replay($plain, DRAW_FILL_NON_ZERO, DRAW_FILL_EVEN_ODD, false);

    expect($plain->log)->toBe(['save', 'transform', 'fill', 'restore'])
        ->and(fn () => $picture->replay($plain))->toThrow(Error::class, '::glyphs()');
});

it('hands glyphs calls over unless told not to', function (): void {
    $picture = picture(fn (DrawRecording $r) => $r->glyphs(glyphRun(), red()));
    $handed = new Writer();
    $told = new Writer();
    $picture->replay($handed, DRAW_FILL_NON_ZERO, DRAW_FILL_EVEN_ODD, true);
    $picture->replay($told);

    expect(array_column($handed->log, 0))->toBe(['glyphs'])
        ->and(array_column($told->log, 0))->toBe(['glyphs']);
});

it('says whether a picture recorded a glyphs call, ink or none', function (): void {
    expect(picture(fn (DrawRecording $r) => $r->glyphs(glyphRun(null), red()))->holdsGlyphs())->toBeTrue()
        ->and(picture(function (DrawRecording $r): void {
            $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO);
            $r->glyphs(glyphRun(), red());
        })->holdsGlyphs())->toBeTrue()
        ->and(picture(fn (DrawRecording $r) => $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO))->holdsGlyphs())->toBeFalse()
        ->and((new DrawPicture(new DrawRecording()))->holdsGlyphs())->toBeFalse();
});

it('says whether a group\'s tree holds a picture with a glyphs call, at any depth, and again after it changes', function (): void {
    $root = new DrawGroup();
    $inner = new DrawGroup();
    $deeper = new DrawGroup();
    $root->attach($inner);
    $inner->attach($deeper);
    $root->attach(picture(fn (DrawRecording $r) => $r->fill(triangle(), red(), DRAW_FILL_NON_ZERO)));

    expect($root->holdsGlyphs())->toBeFalse()
        ->and((new DrawGroup())->holdsGlyphs())->toBeFalse();

    $run = picture(fn (DrawRecording $r) => $r->glyphs(glyphRun(), red()));
    $deeper->attach($run);

    expect($root->holdsGlyphs())->toBeTrue()
        ->and($inner->holdsGlyphs())->toBeTrue()
        ->and($deeper->holdsGlyphs())->toBeTrue();

    $deeper->detach($run);

    expect($root->holdsGlyphs())->toBeFalse();
});
