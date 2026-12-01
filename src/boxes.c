#include "boxes.h"

#include <math.h>

void dl_matrix_identity(double m[6])
{
	m[0] = 1.0;
	m[1] = 0.0;
	m[2] = 0.0;
	m[3] = 1.0;
	m[4] = 0.0;
	m[5] = 0.0;
}

bool dl_matrix_multiply(const double m[6], const double t[6], double out[6], double *bad)
{
	out[0] = m[0] * t[0] + m[2] * t[1];
	out[1] = m[1] * t[0] + m[3] * t[1];
	out[2] = m[0] * t[2] + m[2] * t[3];
	out[3] = m[1] * t[2] + m[3] * t[3];
	out[4] = m[0] * t[4] + m[2] * t[5] + m[4];
	out[5] = m[1] * t[4] + m[3] * t[5] + m[5];

	for (int i = 0; i < 6; i++) {
		if (!isfinite(out[i])) {
			*bad = out[i];
			return false;
		}
	}
	return true;
}

bool dl_matrix_equal(const double a[6], const double b[6])
{
	for (int i = 0; i < 6; i++) {
		if (a[i] != b[i]) {
			return false;
		}
	}
	return true;
}

void dl_box_point(dl_box *box, bool *has, double x, double y)
{
	if (!*has) {
		box->x0 = box->x1 = x;
		box->y0 = box->y1 = y;
		*has = true;
		return;
	}
	if (x < box->x0) {
		box->x0 = x;
	}
	if (y < box->y0) {
		box->y0 = y;
	}
	if (x > box->x1) {
		box->x1 = x;
	}
	if (y > box->y1) {
		box->y1 = y;
	}
}

dl_box dl_box_through(dl_box box, const double m[6])
{
	const double xs[4] = {box.x0, box.x1, box.x1, box.x0};
	const double ys[4] = {box.y0, box.y0, box.y1, box.y1};
	dl_box out = {0.0, 0.0, 0.0, 0.0};
	bool has = false;

	for (int i = 0; i < 4; i++) {
		double x = m[0] * xs[i] + m[2] * ys[i] + m[4];
		double y = m[1] * xs[i] + m[3] * ys[i] + m[5];

		dl_box_point(&out, &has, x, y);
	}
	return out;
}

dl_box dl_box_grown(dl_box box, double by)
{
	dl_box out = {box.x0 - by, box.y0 - by, box.x1 + by, box.y1 + by};

	return out;
}

void dl_box_join(dl_box *box, bool *has, dl_box other)
{
	if (!*has) {
		*box = other;
		*has = true;
		return;
	}
	if (other.x0 < box->x0) {
		box->x0 = other.x0;
	}
	if (other.y0 < box->y0) {
		box->y0 = other.y0;
	}
	if (other.x1 > box->x1) {
		box->x1 = other.x1;
	}
	if (other.y1 > box->y1) {
		box->y1 = other.y1;
	}
}

bool dl_box_equal(dl_box a, dl_box b)
{
	return a.x0 == b.x0 && a.y0 == b.y0 && a.x1 == b.x1 && a.y1 == b.y1;
}

void dl_longest_run(const uint32_t *sequence, size_t n, uint32_t *tails, size_t *tail_at, size_t *previous, bool *stays)
{
	size_t length = 0;

	for (size_t position = 0; position < n; position++) {
		uint32_t value = sequence[position];
		size_t low = 0, high = length;

		while (low < high) {
			size_t middle = (low + high) / 2;

			if (tails[middle] < value) {
				low = middle + 1;
			} else {
				high = middle;
			}
		}
		tails[low] = value;
		tail_at[low] = position;
		/* n stands for "nothing before this one". */
		previous[position] = low > 0 ? tail_at[low - 1] : n;
		if (low == length) {
			length++;
		}
		stays[position] = false;
	}
	for (size_t at = length > 0 ? tail_at[length - 1] : n; at != n; at = previous[at]) {
		stays[at] = true;
	}
}
