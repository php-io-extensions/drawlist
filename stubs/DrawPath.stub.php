<?php

/** @generate-class-entries */

/**
 * A path: subpaths of straight lines and quadratic and cubic Bézier curves, kept in the store as
 * they are built. A subpath starts with moveTo(); lineTo(), quadTo() and cubicTo() extend it;
 * close() joins its end to its start, and a segment after close() starts a new subpath at that
 * start. Every number is finite.
 *
 * Its segments read as lists, ['M', x, y], ['L', x, y], ['Q', cx, cy, x, y],
 * ['C', c1x, c1y, c2x, c2y, x, y] and ['Z']. It keeps them as two blocks of memory: the kinds,
 * one byte for each segment (M 77, L 76, Q 81, C 67, Z 90), and the numbers, the segments'
 * numbers in the same order as 64-bit floats in the machine's byte order (two for M and L, four
 * for Q, six for C, none for Z). Their addresses are plain integers, for a library call that
 * takes memory. A recorded copy's blocks do not change or move while the copy lives. A path still
 * being built may move them when a segment is added: an address it gave holds until then.
 *
 * A new path is empty. A call recorded with a path, and a group clipped by one, keeps the path as
 * it is then: a copy of the same class, made without its constructor and with the values the path's
 * declared properties have, which does not change. The same copy is kept for the same path until a
 * segment is added to it. Adding a segment to such a copy calls its refuseChange(), which throws.
 *
 * The store does not flatten a curve, put a point through a matrix or move a point.
 *
 * It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
class DrawPath
{
    /**
     * @throws DrawListException When a number is not finite.
     * @throws Error When the path is a recorded copy; or what its refuseChange() throws.
     */
    public function moveTo(float $x, float $y): static {}

    /**
     * @throws DrawListException When a number is not finite, or the path has no moveTo() yet.
     * @throws Error When the path is a recorded copy; or what its refuseChange() throws.
     */
    public function lineTo(float $x, float $y): static {}

    /**
     * @throws DrawListException When a number is not finite, or the path has no moveTo() yet.
     * @throws Error When the path is a recorded copy; or what its refuseChange() throws.
     */
    public function quadTo(float $cx, float $cy, float $x, float $y): static {}

    /**
     * @throws DrawListException When a number is not finite, or the path has no moveTo() yet.
     * @throws Error When the path is a recorded copy; or what its refuseChange() throws.
     */
    public function cubicTo(float $c1x, float $c1y, float $c2x, float $c2y, float $x, float $y): static {}

    /**
     * Join the open subpath's end to its start. Nothing when no subpath is open.
     *
     * @throws Error When the path is a recorded copy; or what its refuseChange() throws.
     */
    public function close(): static {}

    /** The segments as lists, every number a float. Made anew on each call. */
    public function ops(): array {}

    /**
     * The box of every point and control point, [x0, y0, x1, y1]; null for a path with no point.
     * A curve stays inside the box of its control points, so the path does too.
     */
    public function bounds(): ?array {}

    /**
     * The rectangle the path is, [min x, min y, max x, max y], when it is one closed axis-aligned
     * rectangle: M, three or four L and an optional Z, in either winding, a fourth L returning to
     * the M's point, every edge with a length. null for any other path.
     */
    public function rect(): ?array {}

    /** Whether this is a recorded copy, whose blocks do not change or move. */
    public function recorded(): bool {}

    /** The address of the kinds, laid out as above; 0 for a path with no segment. */
    public function kindsAddress(): int {}

    /** How many kinds there are: one for each segment. */
    public function kindCount(): int {}

    /** The address of the numbers, laid out as above; 0 when there are none. */
    public function numbersAddress(): int {}

    /** How many numbers there are. */
    public function numberCount(): int {}

    /**
     * Called, with no segment added, when moveTo(), lineTo(), quadTo(), cubicTo() or close() is
     * called on a recorded copy, before the numbers are looked at. A subclass may override it to
     * throw an exception of its own. The copy does not change whatever it does, and when it
     * returns, the Error is thrown.
     *
     * @throws Error Always.
     */
    protected function refuseChange(): void {}
}
