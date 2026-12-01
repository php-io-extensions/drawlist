<?php

/** @generate-class-entries */

/**
 * What one tree looked like the last time it was compared, and where it differs now. Two
 * comparisons of one tree each keep their own.
 *
 * It keeps the group it compares alive. It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
final class DrawComparison
{
    /** @throws Error When the comparison was already constructed. */
    public function __construct(DrawGroup $root) {}

    /**
     * The rects where the tree under the group differs from the last time this method was
     * called on this comparison, each [x, y, width, height] in the group's own space, with the
     * group's matrix applied. The first call reports every picture that draws; an unchanged tree
     * gives an empty list.
     *
     * The tree is walked in paint order. Each picture is taken with the product of the matrices
     * above it, the product of the opacities above it, each clip above it (its segments and the
     * matrix it is under), and its box: the picture's box through that matrix. A picture was
     * there before when the same object was. It reports nothing when all of that is the same and
     * it is in a longest run of pictures that kept their order. Otherwise its old box is
     * reported and then its new box, the new one only when it differs. A picture that is new
     * reports its box. These come in the new paint order; the boxes of pictures that are gone
     * follow, in the old paint order. A picture that draws nothing reports no rect.
     *
     * The comparison keeps what this call saw, the pictures included, until the next call.
     *
     * @return list<array{float, float, float, float}>
     *
     * @throws DrawListException When a product of matrices, a group's or a picture's own, is not
     *                           finite. What was seen last time stays.
     * @throws Error When the comparison was never constructed.
     */
    public function differences(): array {}
}
