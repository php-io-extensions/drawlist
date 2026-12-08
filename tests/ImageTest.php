<?php

declare(strict_types=1);

function drawImage(int $width = 30, int $height = 20): DrawImage
{
    return new DrawImage($width, $height);
}

it('keeps the size it is constructed with', function (): void {
    expect(drawImage(1, 70000)->size())->toBe([1, 70000]);
});

it('refuses a size under one pixel', function (int $width, int $height, array $refused): void {
    expect(refusal(fn () => drawImage($width, $height)))->toBe($refused);
})->with([
    'no width' => [0, 5, [DRAW_LIST_OUT_OF_RANGE, 'width', 0.0]],
    'a height below' => [5, -2, [DRAW_LIST_OUT_OF_RANGE, 'height', -2.0]],
]);

it('is constructed once and cannot be cloned', function (): void {
    $image = drawImage();

    expect(fn () => $image->__construct(1, 1))->toThrow(Error::class, 'A DrawImage is constructed once.')
        ->and($image->size())->toBe([30, 20])
        ->and(fn () => clone $image)->toThrow(Error::class);
});

it('replays an image in recorded order, as the object given, with how it is drawn', function (): void {
    $image = drawImage();
    $picture = picture(function (DrawRecording $r) use ($image): void {
        $r->save();
        $r->image($image);
        $r->restore();
        $r->image($image, 0.25, DRAW_SAMPLING_NEAREST, [10, 5, 20, 15]);
        $r->image($image, 0, DRAW_SAMPLING_SMOOTH);
    });
    $first = new Writer();
    $second = new Writer();
    $picture->replay($first);
    $picture->replay($second);

    expect($first->log)->toBe([
        ['save'],
        ['image', $image, 1.0, null, null],
        ['restore'],
        ['image', $image, 0.25, DRAW_SAMPLING_NEAREST, [10, 5, 20, 15]],
        ['image', $image, 0.0, DRAW_SAMPLING_SMOOTH, null],
    ])
        ->and($second->log)->toBe($first->log);
});

it('gives image() the value for the sampling each was recorded with, null for none, and keeps neither', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->image(drawImage(), 1.0, DRAW_SAMPLING_NEAREST);
        $r->image(drawImage(), 1.0, DRAW_SAMPLING_SMOOTH);
        $r->image(drawImage());
    });
    $smooth = new stdClass();
    $nearest = new stdClass();
    $watch = [WeakReference::create($smooth), WeakReference::create($nearest)];
    $writer = new Writer();
    $picture->replay($writer, smooth: $smooth, nearest: $nearest);

    expect($writer->log[0][3])->toBe($nearest)
        ->and($writer->log[1][3])->toBe($smooth)
        ->and($writer->log[2][3])->toBeNull();

    unset($smooth, $nearest, $writer);

    expect([$watch[0]->get(), $watch[1]->get()])->toBe([null, null]);
});

it('hands back a subclass\'s image as the object given, and lets it go with the picture', function (): void {
    $image = new class(4, 4) extends DrawImage {
        public string $held = 'kept';
    };
    $watch = WeakReference::create($image);
    $writer = new Writer();
    $picture = picture(fn (DrawRecording $r) => $r->image($image));
    $picture->replay($writer);

    expect($writer->log[0][1])->toBe($image)
        ->and($writer->log[0][1]->held)->toBe('kept');

    unset($image, $writer);

    expect($watch->get())->not->toBeNull();

    unset($picture);

    expect($watch->get())->toBeNull();
});

it('lets a cycle through an image be collected', function (): void {
    $image = new class(4, 4) extends DrawImage {
        public ?DrawPicture $picture = null;
    };
    $watch = WeakReference::create($image);
    $image->picture = picture(fn (DrawRecording $r) => $r->image($image));
    unset($image);
    gc_collect_cycles();

    expect($watch->get())->toBeNull();
});

it('refuses an image it cannot record, and records nothing', function (array $arguments, array $refused): void {
    $recording = new DrawRecording();

    expect(refusal(fn () => $recording->image(drawImage(), ...$arguments)))->toBe($refused)
        ->and((new DrawPicture($recording))->holdsImages())->toBeFalse();
})->with([
    'an opacity below 0' => [[-0.5], [DRAW_LIST_OUT_OF_RANGE, 'opacity', -0.5]],
    'an opacity above 1' => [[1.5], [DRAW_LIST_OUT_OF_RANGE, 'opacity', 1.5]],
    'an opacity not finite' => [[INF], [DRAW_LIST_NOT_FINITE, 'opacity', INF]],
    'a sampling that is none' => [[1.0, 2], [DRAW_LIST_OUT_OF_RANGE, 'sampling', 2.0]],
    'a part of three' => [[1.0, null, [0, 0, 5]], [DRAW_LIST_BAD_LIST, 'part', 3.0]],
    'a part with a float' => [[1.0, null, [0, 0, 5.0, 5]], [DRAW_LIST_BAD_LIST, 'part', 2.0]],
    'a part with keys' => [[1.0, null, ['x' => 0, 'y' => 0, 'w' => 5, 'h' => 5]], [DRAW_LIST_BAD_LIST, 'part', 0.0]],
    'a part left of it' => [[1.0, null, [-1, 0, 5, 5]], [DRAW_LIST_OUT_OF_RANGE, 'part', -1.0]],
    'a part past its right' => [[1.0, null, [30, 0, 1, 1]], [DRAW_LIST_OUT_OF_RANGE, 'part', 30.0]],
    'a part too wide' => [[1.0, null, [10, 0, 21, 5]], [DRAW_LIST_OUT_OF_RANGE, 'part', 21.0]],
    'a part too tall' => [[1.0, null, [0, 10, 5, 11]], [DRAW_LIST_OUT_OF_RANGE, 'part', 11.0]],
    'a part of no width' => [[1.0, null, [0, 0, 0, 5]], [DRAW_LIST_OUT_OF_RANGE, 'part', 0.0]],
    'a part at the end of an int' => [[1.0, null, [1, 1, PHP_INT_MAX, 5]], [DRAW_LIST_OUT_OF_RANGE, 'part', (float) PHP_INT_MAX]],
]);

it('takes a part that is the whole image or its last pixel', function (): void {
    $writer = new Writer();
    picture(function (DrawRecording $r): void {
        $r->image(drawImage(), part: [0, 0, 30, 20]);
        $r->image(drawImage(), part: [29, 19, 1, 1]);
    })->replay($writer);

    expect(array_column($writer->log, 4))->toBe([[0, 0, 30, 20], [29, 19, 1, 1]]);
});

it('refuses an image a subclass never constructed, what is no image, and a spent recording', function (): void {
    $unmade = new class extends DrawImage {
        public function __construct() {}
    };
    $recording = new DrawRecording();
    $spent = new DrawRecording();
    new DrawPicture($spent);

    expect(fn () => $recording->image($unmade))->toThrow(Error::class, 'was never constructed.')
        ->and(fn () => $recording->image(red()))->toThrow(TypeError::class)
        ->and(fn () => $spent->image(drawImage()))->toThrow(Error::class);
});

it('boxes an image by its size, or its part\'s, through the current matrix', function (): void {
    $moved = picture(function (DrawRecording $r): void {
        $r->transform(move(100.0, 50.0));
        $r->image(drawImage());
    });
    // A quarter turn, x' = -y, y' = x: (0, 0)-(30, 20) goes to (-20, 0)-(0, 30).
    $turned = picture(function (DrawRecording $r): void {
        $r->transform(matrix(0.0, 1.0, -1.0, 0.0));
        $r->image(drawImage());
    });
    // A part's top-left is at the origin: 4 by 3, scaled by 2.
    $part = picture(function (DrawRecording $r): void {
        $r->transform(matrix(2.0, 0.0, 0.0, 2.0));
        $r->image(drawImage(), part: [20, 10, 4, 3]);
    });
    $joined = picture(function (DrawRecording $r): void {
        $r->fill(triangle(-5.0, -5.0), red(), DRAW_FILL_NON_ZERO);
        $r->image(drawImage());
    });

    expect($moved->box())->toBe([100.0, 50.0, 130.0, 70.0])
        ->and($turned->box())->toBe([-20.0, 0.0, 0.0, 30.0])
        ->and($part->box())->toBe([0.0, 0.0, 8.0, 6.0])
        ->and($joined->box())->toBe([-5.0, -5.0, 30.0, 20.0]);
});

it('compares a picture of an image by its box', function (): void {
    $root = new DrawGroup();
    $root->attach(picture(fn (DrawRecording $r) => $r->image(drawImage())));
    $compare = new DrawComparison($root);

    expect($compare->differences())->toBe([[0.0, 0.0, 30.0, 20.0]]);

    $root->setMatrix(move(0.0, 40.0));

    expect($compare->differences())->toBe([[0.0, 0.0, 30.0, 20.0], [0.0, 40.0, 30.0, 20.0]]);
});

it('passes every image call over when told to, and looks up no image()', function (): void {
    $plain = new class {
        /** @var list<string> */
        public array $log = [];

        public function save(): void
        {
            $this->log[] = 'save';
        }

        public function restore(): void
        {
            $this->log[] = 'restore';
        }
    };
    $picture = picture(function (DrawRecording $r): void {
        $r->save();
        $r->image(drawImage(), part: [0, 0, 1, 1]);
        $r->restore();
    });
    $picture->replay($plain, images: false);

    expect($plain->log)->toBe(['save', 'restore'])
        ->and(fn () => $picture->replay($plain))->toThrow(Error::class, '::image()');
});

it('passes runs and images over apart', function (): void {
    $picture = picture(function (DrawRecording $r): void {
        $r->glyphs(new DrawGlyphRun(null), red());
        $r->image(drawImage());
    });
    $runs = new Writer();
    $images = new Writer();
    $picture->replay($runs, images: false);
    $picture->replay($images, glyphs: false);

    expect(array_column($runs->log, 0))->toBe(['glyphs'])
        ->and(array_column($images->log, 0))->toBe(['image'])
        ->and($picture->holdsGlyphs())->toBeTrue()
        ->and($picture->holdsImages())->toBeTrue();
});

it('ends the replay at what a reader\'s image() throws', function (): void {
    $reader = new class {
        public int $calls = 0;

        public function image(DrawImage $image, float $opacity, mixed $sampling, ?array $part): void
        {
            $this->calls++;
            throw new RuntimeException('no');
        }
    };
    $picture = picture(function (DrawRecording $r): void {
        $r->image(drawImage(), part: [0, 0, 2, 2]);
        $r->image(drawImage());
    });

    expect(fn () => $picture->replay($reader))->toThrow(RuntimeException::class, 'no')
        ->and($reader->calls)->toBe(1);
});

it('replays an image and its part onto a reader that takes calls by __call', function (): void {
    $reader = new class {
        /** @var list<array{string, array}> */
        public array $log = [];

        public function __call(string $name, array $arguments): void
        {
            $this->log[] = [$name, $arguments];
        }
    };
    $image = drawImage();
    picture(function (DrawRecording $r) use ($image): void {
        $r->image($image, 0.5, null, [1, 2, 3, 4]);
        $r->image($image);
    })->replay($reader);

    expect($reader->log)->toBe([['image', [$image, 0.5, null, [1, 2, 3, 4]]], ['image', [$image, 1.0, null, null]]]);
});

it('says whether a picture, or a group\'s tree at any depth, recorded an image, and again after it changes', function (): void {
    $root = new DrawGroup();
    $inner = new DrawGroup();
    $root->attach($inner);
    $root->attach(picture(fn (DrawRecording $r) => $r->glyphs(new DrawGlyphRun(null), red())));
    $image = picture(fn (DrawRecording $r) => $r->image(drawImage()));

    expect($root->holdsImages())->toBeFalse()
        ->and($image->holdsImages())->toBeTrue()
        ->and($image->holdsGlyphs())->toBeFalse()
        ->and(pictureAt()->holdsImages())->toBeFalse();

    $inner->attach($image);

    expect($root->holdsImages())->toBeTrue()
        ->and($inner->holdsImages())->toBeTrue();

    $inner->detach($image);

    expect($root->holdsImages())->toBeFalse();
});
