<?php

/** @generate-class-entries */

/**
 * DrawListException's code: there is no point to start from: lineTo(), quadTo() or cubicTo()
 * came before any moveTo(). $what is the method, $value 0.
 *
 * @var int
 * @cvalue DL_NO_START
 */
const DRAW_LIST_NO_START = UNKNOWN;

/**
 * DrawListException's code: a number is not finite, as given or as arithmetic on it left it.
 * $what is the argument's name ('matrix' for a product of matrices), $value the number.
 *
 * @var int
 * @cvalue DL_NOT_FINITE
 */
const DRAW_LIST_NOT_FINITE = UNKNOWN;

/**
 * DrawListException's code: a number is finite and outside what its argument takes: a width,
 * a dash or a reach below 0, a miter limit below 1, an opacity or a component outside 0..1,
 * offsets that fall, a radius of 0 or less, two gradient points that are one, or a number that
 * is none of the constants asked for. $what is the argument's name, $value the number.
 *
 * @var int
 * @cvalue DL_OUT_OF_RANGE
 */
const DRAW_LIST_OUT_OF_RANGE = UNKNOWN;

/**
 * DrawListException's code: a recording's save() and restore() calls do not pair. $what is
 * 'restore' when one came with no save() open before it, 'save' when a save() was left open.
 *
 * @var int
 * @cvalue DL_UNPAIRED
 */
const DRAW_LIST_UNPAIRED = UNKNOWN;

/**
 * DrawListException's code: attach() was given a node that a group already holds.
 * $what is 'child'.
 *
 * @var int
 * @cvalue DL_HELD
 */
const DRAW_LIST_HELD = UNKNOWN;

/**
 * DrawListException's code: attach() was given the group itself, or a group it is under.
 * $what is 'child'.
 *
 * @var int
 * @cvalue DL_UNDER_ITSELF
 */
const DRAW_LIST_UNDER_ITSELF = UNKNOWN;

/**
 * DrawListException's code: a gradient's geometry or stops are not laid out as asked: the wrong
 * count, no stop, or an entry that is not numbers. $what is 'geometry', 'stops' or 'dashes',
 * $value the entry's place.
 *
 * @var int
 * @cvalue DL_BAD_LIST
 */
const DRAW_LIST_BAD_LIST = UNKNOWN;

/**
 * A fill covers what its path winds around a net number of times other than zero.
 *
 * @var int
 * @cvalue DL_FILL_NON_ZERO
 */
const DRAW_FILL_NON_ZERO = UNKNOWN;

/**
 * A fill covers what a line from it crosses the path an odd number of times to reach.
 *
 * @var int
 * @cvalue DL_FILL_EVEN_ODD
 */
const DRAW_FILL_EVEN_ODD = UNKNOWN;

/**
 * A stroke stops square at the end of an open subpath.
 *
 * @var int
 * @cvalue DL_CAP_BUTT
 */
const DRAW_CAP_BUTT = UNKNOWN;

/**
 * A half circle is added past the end.
 *
 * @var int
 * @cvalue DL_CAP_ROUND
 */
const DRAW_CAP_ROUND = UNKNOWN;

/**
 * A half square is added past the end.
 *
 * @var int
 * @cvalue DL_CAP_SQUARE
 */
const DRAW_CAP_SQUARE = UNKNOWN;

/**
 * The outer edges meet in a point, until the miter limit cuts it.
 *
 * @var int
 * @cvalue DL_JOIN_MITER
 */
const DRAW_JOIN_MITER = UNKNOWN;

/**
 * The corner is an arc.
 *
 * @var int
 * @cvalue DL_JOIN_ROUND
 */
const DRAW_JOIN_ROUND = UNKNOWN;

/**
 * The corner is cut off straight.
 *
 * @var int
 * @cvalue DL_JOIN_BEVEL
 */
const DRAW_JOIN_BEVEL = UNKNOWN;

/**
 * Past its ends a gradient keeps its end colors.
 *
 * @var int
 * @cvalue DL_SPREAD_PAD
 */
const DRAW_SPREAD_PAD = UNKNOWN;

/**
 * Past its ends a gradient starts over.
 *
 * @var int
 * @cvalue DL_SPREAD_REPEAT
 */
const DRAW_SPREAD_REPEAT = UNKNOWN;

/**
 * Past its ends a gradient runs back, then forward again.
 *
 * @var int
 * @cvalue DL_SPREAD_REFLECT
 */
const DRAW_SPREAD_REFLECT = UNKNOWN;

/**
 * A gradient along the line from one point to another.
 *
 * @var int
 * @cvalue DL_GRADIENT_LINEAR
 */
const DRAW_GRADIENT_LINEAR = UNKNOWN;

/**
 * A gradient out from a center to a radius.
 *
 * @var int
 * @cvalue DL_GRADIENT_RADIAL
 */
const DRAW_GRADIENT_RADIAL = UNKNOWN;
