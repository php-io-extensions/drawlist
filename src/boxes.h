/*
 * Matrices, boxes and the longest run that kept its order. Plain C, no Zend.
 *
 * A matrix is six doubles a, b, c, d, e, f: x' = a·x + c·y + e, y' = b·x + d·y + f.
 * Every product and sum is worked in the order .okf/api/picture.md writes down, and a
 * minimum or maximum keeps the first of two that do not compare as less or greater.
 */
#ifndef DL_BOXES_H
#define DL_BOXES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
	double x0, y0, x1, y1;
} dl_box;

void dl_matrix_identity(double m[6]);

/*
 * out = m × t: a point goes through t first, then through m. out may be neither m nor t.
 * False when a component of the product is not finite; the first such is left in *bad.
 */
bool dl_matrix_multiply(const double m[6], const double t[6], double out[6], double *bad);

/* Whether every component of the two is equal. */
bool dl_matrix_equal(const double a[6], const double b[6]);

/* Widen box to hold (x, y); a box that holds nothing yet becomes that point. */
void dl_box_point(dl_box *box, bool *has, double x, double y);

/* The box of the four corners of box once they go through m. */
dl_box dl_box_through(dl_box box, const double m[6]);

/* box with every side moved out by `by`. */
dl_box dl_box_grown(dl_box box, double by);

/* Widen box to hold `other`; a box that holds nothing yet becomes it. */
void dl_box_join(dl_box *box, bool *has, dl_box other);

/* Whether every side of the two is equal. */
bool dl_box_equal(dl_box a, dl_box b);

/*
 * Marks in `stays` the positions of a longest increasing run of `sequence`, n distinct
 * numbers (patience sorting). tails, tail_at and previous are scratch space for n entries each.
 */
void dl_longest_run(const uint32_t *sequence, size_t n, uint32_t *tails, size_t *tail_at, size_t *previous, bool *stays);

#endif
