<?php

/** @generate-class-entries */

/**
 * Something the store refused. getCode() is one of the DRAW_LIST_NO_START ..
 * DRAW_LIST_BAD_LIST constants. It is an InvalidArgumentException: what was given cannot
 * be kept.
 */
class DrawListException extends InvalidArgumentException
{
    /** The argument, or the call, the refusal is about; '' when it is about neither. */
    public string $what = '';

    /** The number that was refused, or an entry's place in its list; 0.0 otherwise. */
    public float $value = 0.0;
}
