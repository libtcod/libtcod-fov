/* BSD 3-Clause License
 *
 * Copyright © 2008-2023, Jice and the libtcod contributors.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * 3. Neither the name of the copyright holder nor the names of its
 *    contributors may be used to endorse or promote products derived from
 *    this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */
#pragma once
#ifndef TCODFOV_BRESENHAM_H_
#define TCODFOV_BRESENHAM_H_

#include <stdbool.h>
#include <stddef.h>

#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif
/**
 *  \brief A callback to be passed to TCODFOV_line
 *
 *  The points given to the callback include both the starting and ending
 *  positions.
 *
 *  \param x
 *  \param y
 *  \return As long as this callback returns true it will be called with the
 *          next x,y point on the line.
 */
typedef bool (*TCODFOV_line_listener_t)(int x, int y);

/* atomic callback function. Stops when the callback returns false */
TCODFOV_PUBLIC bool TCODFOV_line(int xFrom, int yFrom, int xTo, int yTo, TCODFOV_line_listener_t listener);
/**
 *  \brief A struct used for computing a bresenham line.
 */
typedef struct TCODFOV_bresenham_data_t {
  int stepx;
  int stepy;
  int e;
  int deltax;
  int deltay;
  int origx;
  int origy;
  int destx;
  int desty;
} TCODFOV_bresenham_data_t;

TCODFOV_PUBLIC void TCODFOV_line_init_mt(int xFrom, int yFrom, int xTo, int yTo, TCODFOV_bresenham_data_t* data);
TCODFOV_PUBLIC bool TCODFOV_line_step_mt(
    int* __restrict xCur, int* __restrict yCur, TCODFOV_bresenham_data_t* __restrict data);

/// @brief Write a slice of a Bresenham line as interleaved x,y coordinates.
///
/// Most callers use `start = 0` to include `{begin_x, begin_y}` at index zero,
/// or `start = 1` to skip it. Larger values skip more points.
/// If `out_xy` is not NULL, exactly `out_n` points are written on success.
/// A short buffer truncates the line. A longer buffer continues past the endpoint,
/// repeating the point if the endpoints coincide.
///
/// @code{.c}
/// #include <libtcod-fov/bresenham.h>
/// #include <stdio.h>
/// #include <stdlib.h>
///
/// int main(void) {
///   // Skip (0, 0) and print the ten points through (5, 10).
///   const ptrdiff_t length = TCODFOV_bresenham_compute(0, 0, 5, 10, 1, 0, NULL);
///   if (length <= 0) return EXIT_FAILURE;
///   int* xy = malloc((size_t)length * 2 * sizeof(*xy));
///   if (!xy) return EXIT_FAILURE;
///   TCODFOV_bresenham_compute(0, 0, 5, 10, 1, length, xy);
///   for (ptrdiff_t i = 0; i < length; ++i) {
///     printf("%d, %d\n", xy[2 * i], xy[2 * i + 1]);
///   }
///   free(xy);
///   return EXIT_SUCCESS;
/// }
/// @endcode
///
/// @param begin_x Starting X coordinate.
/// @param begin_y Starting Y coordinate.
/// @param end_x Target X coordinate.
/// @param end_y Target Y coordinate.
/// @param start Zero-based index of the first point to write.
/// @param out_n Number of points to write, independent of the return value.
/// @param out_xy Space for 2 * out_n integers, or NULL to query the length.
/// @return The number of points from `start` through `{end_x, end_y}`, including
///     the endpoint regardless of `out_n`. Returns zero if `start` is past the endpoint.
///     A negative `start` or `out_n`, an unrepresentable length, or an out-of-range
///     output coordinate returns a negative error code and leaves `out_xy` unchanged.
/// @versionadded{Unreleased}
TCODFOV_PUBLIC ptrdiff_t TCODFOV_bresenham_compute(
    int begin_x, int begin_y, int end_x, int end_y, ptrdiff_t start, ptrdiff_t out_n, int* __restrict out_xy);

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus
#endif  // TCODFOV_BRESENHAM_H_
