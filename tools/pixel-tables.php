<?php

declare(strict_types=1);

/*
| Writes src/pixel_tables.c: the three fixed tables muxing reads. Run from the package root:
|
|     php tools/pixel-tables.php [seed] [sigma] [start]
|
| The defaults, 1, 1.5 and 409, made the committed tables. Running it again with them writes the same bytes, and it
| prints the SHA-256 of the tile's 4096 bytes and of the back table's 65536, which .okf/api/muxing.md records.
|
| Linear light: for each stored value v of 0..255, c = v / 255, linear = c / 12.92 when c <= 0.04045, else
| ((c + 0.055) / 1.055) ** 2.4 (the sRGB transfer function), and the entry is round(linear * 65535), halves away
| from zero.
|
| Back to stored: for each linear light 0..65535, the stored value v whose linear-light entry is nearest it, by
| |entry - light|; a tie goes to the lower v.
|
| Blue noise: a 64 by 64 tile by void-and-cluster (Ulichney, 1993) on a torus. The energy of a cell is the sum of
| exp(-(dx * dx + dy * dy) / (2 * sigma * sigma)) over the set cells, dx and dy the shortest wrapped distances. A tie
| between cells goes to the first in row order. mt_srand(seed, MT_RAND_MT19937); `start` distinct cells, each the first
| unset one from mt_rand(0, 4095), make the starting pattern. Then:
|   1. The tightest cluster (the set cell of most energy) is cleared and the largest void (the clear cell of least
|      energy) is set, until the cell set is the cell just cleared.
|   2. From that pattern, the tightest cluster is cleared again and again; the cell cleared when n cells were set
|      takes rank n - 1.
|   3. From that pattern again, the largest void is set again and again; the cell set when n cells were set takes
|      rank n, until every cell has a rank.
| The threshold of a cell is its rank divided by 16, rounded down (0..255, each value 16 times).
*/

const SIDE = 64;
const CELLS = SIDE * SIDE;
$seed = (int) ($argv[1] ?? 1);
$sigma = (float) ($argv[2] ?? 1.5);
$start = (int) ($argv[3] ?? 409);

function linearLight(): array
{
    $table = [];
    for ($v = 0; $v < 256; $v++) {
        $c = $v / 255;
        $linear = $c <= 0.04045 ? $c / 12.92 : (($c + 0.055) / 1.055) ** 2.4;
        $table[] = (int) round($linear * 65535);
    }

    return $table;
}

/** The energy one set cell at (0, 0) gives each cell of the torus. */
function kernel(float $sigma): array
{
    $kernel = [];
    for ($y = 0; $y < SIDE; $y++) {
        $dy = min($y, SIDE - $y);
        for ($x = 0; $x < SIDE; $x++) {
            $dx = min($x, SIDE - $x);
            $kernel[$y * SIDE + $x] = exp(-($dx * $dx + $dy * $dy) / (2 * $sigma * $sigma));
        }
    }

    return $kernel;
}

/** Adds the energy of the cell at `at`, times `sign`, to every cell. */
function spread(array &$energy, array $kernel, int $at, float $sign): void
{
    $ax = $at % SIDE;
    $ay = intdiv($at, SIDE);
    for ($y = 0; $y < SIDE; $y++) {
        $row = (($y - $ay + SIDE) % SIDE) * SIDE;
        for ($x = 0; $x < SIDE; $x++) {
            $energy[$y * SIDE + $x] += $sign * $kernel[$row + ($x - $ax + SIDE) % SIDE];
        }
    }
}

/** The set cell of most energy (`set` true) or the clear cell of least. */
function pick(array $pattern, array $energy, bool $set): int
{
    $best = -1;
    for ($i = 0; $i < CELLS; $i++) {
        if ($pattern[$i] !== $set) {
            continue;
        }
        if ($best < 0 || ($set ? $energy[$i] > $energy[$best] : $energy[$i] < $energy[$best])) {
            $best = $i;
        }
    }

    return $best;
}

function energyOf(array $pattern, array $kernel): array
{
    $energy = array_fill(0, CELLS, 0.0);
    foreach ($pattern as $i => $on) {
        if ($on) {
            spread($energy, $kernel, $i, 1.0);
        }
    }

    return $energy;
}

function blueNoise(int $seed, float $sigma, int $start): array
{
    $kernel = kernel($sigma);
    mt_srand($seed, MT_RAND_MT19937);
    $pattern = array_fill(0, CELLS, false);
    for ($n = 0; $n < $start;) {
        $i = mt_rand(0, CELLS - 1);
        if (!$pattern[$i]) {
            $pattern[$i] = true;
            $n++;
        }
    }

    $energy = energyOf($pattern, $kernel);
    while (true) {
        $cluster = pick($pattern, $energy, true);
        $pattern[$cluster] = false;
        spread($energy, $kernel, $cluster, -1.0);
        $void = pick($pattern, $energy, false);
        $pattern[$void] = true;
        spread($energy, $kernel, $void, 1.0);
        if ($void === $cluster) {
            break;
        }
    }

    $rank = array_fill(0, CELLS, -1);
    $working = $pattern;
    $workingEnergy = $energy;
    for ($n = $start; $n > 0; $n--) {
        $cluster = pick($working, $workingEnergy, true);
        $working[$cluster] = false;
        spread($workingEnergy, $kernel, $cluster, -1.0);
        $rank[$cluster] = $n - 1;
    }

    for ($n = $start; $n < CELLS; $n++) {
        $void = pick($pattern, $energy, false);
        $pattern[$void] = true;
        spread($energy, $kernel, $void, 1.0);
        $rank[$void] = $n;
    }

    return array_map(fn (int $r): int => intdiv($r, 16), $rank);
}

function storedOf(array $linear): array
{
    $table = [];
    $v = 0;
    for ($light = 0; $light < 65536; $light++) {
        while ($v < 255 && abs($linear[$v + 1] - $light) < abs($linear[$v] - $light)) {
            $v++;
        }
        $table[] = $v;
    }

    return $table;
}

function rows(array $values, int $perRow): string
{
    $lines = [];
    foreach (array_chunk($values, $perRow) as $chunk) {
        $lines[] = "\t" . implode(', ', $chunk) . ',';
    }

    return implode("\n", $lines);
}

$linear = linearLight();
$noise = blueNoise($seed, $sigma, $start);
$stored = storedOf($linear);

$c = <<<C
/*
 * The fixed tables of muxing, written by tools/pixel-tables.php, which says how each is made. Do not edit by hand:
 * change the script and run it again.
 */

#include "pixels.h"

/* Stored value 0..255 to linear light 0..65535. */
const uint16_t px_linear[256] = {
%s
};

/* A 64 by 64 blue-noise tile of thresholds 0..255, rows top to bottom. */
const uint8_t px_noise[PX_NOISE_SIDE * PX_NOISE_SIDE] = {
%s
};

/* Linear light 0..65535 to the nearest stored value; a tie goes to the lower. */
const uint8_t px_stored_of[65536] = {
%s
};

C;

file_put_contents(__DIR__ . '/../src/pixel_tables.c', sprintf($c, rows($linear, 16), rows($noise, 32), rows($stored, 32)));

echo 'tile ', hash('sha256', pack('C*', ...$noise)), "\n";
echo 'stored ', hash('sha256', pack('C*', ...$stored)), "\n";
