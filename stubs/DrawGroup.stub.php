<?php

/** @generate-class-entries */

/**
 * A branch of a tree: pictures and groups in paint order, and a matrix, a clip and an opacity
 * that apply to everything under it.
 *
 * A node is held by one group at a time. A group keeps its children alive; a child does not keep
 * its group alive, and has no holder once that group is gone.
 *
 * A new group has no children, no matrix, no clip, an opacity of 1.0 and revision 1. The
 * revision rises by 1, here and in every group above, when attach() or detach() changes the
 * children, or a set method changes a value. Setting what the group already has changes
 * nothing, and what it already holds stays held.
 *
 * Every method that gives a node back gives the object that was attached. It cannot be cloned.
 *
 * @strict-properties
 * @not-serializable
 */
final class DrawGroup
{
    /**
     * Put $child last in paint order.
     *
     * @throws DrawListException When a group already holds $child, or $child is this group or a
     *                           group this one is under. Nothing changes.
     */
    public function attach(DrawGroup|DrawPicture $child): void {}

    /** Take $child out. False, and nothing changes, when this group does not hold it. */
    public function detach(DrawGroup|DrawPicture $child): bool {}

    /** The group that holds this one, the same object; null when none does. */
    public function holder(): ?DrawGroup {}

    /** @return list<DrawGroup|DrawPicture> The children in paint order, the same objects. */
    public function children(): array {}

    /** Whether a picture under the group, at any depth, recorded a glyphs call. */
    public function holdsGlyphs(): bool {}

    /** Whether a picture under the group, at any depth, recorded an image call. */
    public function holdsImages(): bool {}

    public function revision(): int {}

    /**
     * The matrix of everything under the group; null for none. Six numbers equal to the ones
     * held change nothing; no matrix and an identity matrix are different.
     */
    public function setMatrix(?DrawMatrix $matrix): void {}

    /** The matrix held, the same object; null when there is none. */
    public function matrix(): ?DrawMatrix {}

    /**
     * The clip of everything under the group, drawn under the group's matrix and those above it;
     * null for none. A path with the same kinds and the same bytes of numbers as the one held
     * changes nothing: -0.0 is not 0.0.
     * The path is kept as it is now (see DrawPath).
     */
    public function setClipPath(?DrawPath $path): void {}

    /** The path held, the same object; null when there is no clip. */
    public function clipPath(): ?DrawPath {}

    /**
     * How opaque everything under the group is, 0.0 to 1.0.
     *
     * @throws DrawListException When $opacity is not finite or is outside 0..1.
     */
    public function setOpacity(float $opacity): void {}

    public function opacity(): float {}
}
