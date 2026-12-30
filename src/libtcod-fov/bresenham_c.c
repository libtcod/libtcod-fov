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
#include <limits.h>
#include <stdint.h>

#include "bresenham.h"
#include "error.h"
#include "utility.h"

ptrdiff_t TCODFOV_bresenham_compute(
    int begin_x, int begin_y, int end_x, int end_y, ptrdiff_t start, ptrdiff_t out_n, int* __restrict out_xy) {
  if (start < 0 || out_n < 0) return TCODFOV_set_error("Negative Bresenham offset or count.");
  const int64_t dx = (int64_t)end_x - begin_x;
  const int64_t dy = (int64_t)end_y - begin_y;
  const int64_t major = TCODFOV_MAX(TCODFOV_ABS(dx), TCODFOV_ABS(dy));
  const int64_t minor = TCODFOV_MIN(TCODFOV_ABS(dx), TCODFOV_ABS(dy));
  const int64_t length = TCODFOV_MAX(major + 1 - start, 0);
  if (length > PTRDIFF_MAX) return TCODFOV_set_error("Bresenham length exceeds PTRDIFF_MAX.");
  if (!out_xy || !out_n) return (ptrdiff_t)length;
  if (!major) {
    for (ptrdiff_t i = 0; i < out_n; ++i) {
      *out_xy++ = begin_x;
      *out_xy++ = begin_y;
    }
    return (ptrdiff_t)length;
  }

  const bool steep = TCODFOV_ABS(dy) > TCODFOV_ABS(dx);
  const int step_x = dx < 0 ? -1 : 1;
  const int step_y = dy < 0 ? -1 : 1;
  // Both coordinates are monotone. Check the last point before writing anything.
  const int64_t room_x = step_x > 0 ? (int64_t)INT_MAX - begin_x : (int64_t)begin_x - INT_MIN;
  const int64_t room_y = step_y > 0 ? (int64_t)INT_MAX - begin_y : (int64_t)begin_y - INT_MIN;
  const uint64_t last = (uint64_t)start + (uint64_t)out_n - 1;
  // Round exact half steps toward the origin, as in TCODFOV_line_step_mt.
  const int64_t bias = (major - 1) / 2;
  if (last > (uint64_t)(steep ? room_y : room_x) ||
      (last * minor + bias) / major > (uint64_t)(steep ? room_x : room_y)) {
    return TCODFOV_set_error("Bresenham output exceeds the coordinate range.");
  }

  // Seek directly to start, retaining the remainder for incremental steps.
  const uint64_t offset = (uint64_t)start * minor + bias;
  int64_t y = (int64_t)(offset / major);
  int64_t error = (int64_t)(offset % major);
  for (int64_t x = start; out_n > 0; ++x, --out_n) {
    *out_xy++ = (int)(begin_x + step_x * (steep ? y : x));
    *out_xy++ = (int)(begin_y + step_y * (steep ? x : y));
    error += minor;
    if (error >= major) {
      error -= major;
      ++y;
    }
  }
  return (ptrdiff_t)length;
}

/**
 *  \file bresenham_c.c
 *  \brief bresenham line drawing
 */
/**
 *  \brief Initialize a TCODFOV_bresenham_data_t struct.
 *
 *  \param xFrom The starting x position.
 *  \param yFrom The starting y position.
 *  \param xTo The ending x position.
 *  \param yTo The ending y position.
 *  \param data Pointer to a TCODFOV_bresenham_data_t struct.
 *
 *  After calling this function you use TCODFOV_line_step_mt to iterate
 *  over the individual points on the line.
 */
void TCODFOV_line_init_mt(int xFrom, int yFrom, int xTo, int yTo, TCODFOV_bresenham_data_t* data) {
  data->origx = xFrom;
  data->origy = yFrom;
  data->destx = xTo;
  data->desty = yTo;
  data->deltax = xTo - xFrom;
  data->deltay = yTo - yFrom;
  if (data->deltax > 0) {
    data->stepx = 1;
  } else if (data->deltax < 0) {
    data->stepx = -1;
  } else
    data->stepx = 0;
  if (data->deltay > 0) {
    data->stepy = 1;
  } else if (data->deltay < 0) {
    data->stepy = -1;
  } else
    data->stepy = 0;
  if (data->stepx * data->deltax > data->stepy * data->deltay) {
    data->e = data->stepx * data->deltax;
    data->deltax *= 2;
    data->deltay *= 2;
  } else {
    data->e = data->stepy * data->deltay;
    data->deltax *= 2;
    data->deltay *= 2;
  }
}
/**
 *  \brief Get the next point on a line, returns true once the line has ended.
 *
 *  \param xCur An int pointer to fill with the next x position.
 *  \param yCur An int pointer to fill with the next y position.
 *  \param data Pointer to a initialized TCODFOV_bresenham_data_t struct.
 *  \return true after the ending point has been reached.
 *
 *  The starting point is excluded by this function.
 *  After the ending point is reached, the next call will return true.
 */
bool TCODFOV_line_step_mt(int* __restrict xCur, int* __restrict yCur, TCODFOV_bresenham_data_t* __restrict data) {
  if (data->stepx * data->deltax > data->stepy * data->deltay) {
    if (data->origx == data->destx) return true;
    data->origx += data->stepx;
    data->e -= data->stepy * data->deltay;
    if (data->e < 0) {
      data->origy += data->stepy;
      data->e += data->stepx * data->deltax;
    }
  } else {
    if (data->origy == data->desty) return true;
    data->origy += data->stepy;
    data->e -= data->stepx * data->deltax;
    if (data->e < 0) {
      data->origx += data->stepx;
      data->e += data->stepy * data->deltay;
    }
  }
  *xCur = data->origx;
  *yCur = data->origy;
  return false;
}
/**
 *  \brief Iterate over a line using a callback.
 *
 *  \param xo The origin x position.
 *  \param yo The origin y position.
 *  \param xd The destination x position.
 *  \param yd The destination y position.
 *  \param listener A TCODFOV_line_listener_t callback.
 *  \return true if the line was completely exhausted by the callback.
 *
 *  \verbatim embed:rst:leading-asterisk
 *  .. versionchanged:: 1.6.6
 *    This function is now reentrant.
 *  \endverbatim
 */
bool TCODFOV_line(int xo, int yo, int xd, int yd, TCODFOV_line_listener_t listener) {
  TCODFOV_bresenham_data_t data;
  TCODFOV_line_init_mt(xo, yo, xd, yd, &data);
  do {
    if (!listener(xo, yo)) return false;
  } while (!TCODFOV_line_step_mt(&xo, &yo, &data));
  return true;
}
