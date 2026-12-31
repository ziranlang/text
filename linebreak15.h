#ifndef ZIRAN_TEXT_LINEBREAK15_H
#define ZIRAN_TEXT_LINEBREAK15_H

#include "linebreak15-data.h"

/* Unicode 15.0 streaming profile. The generated trie and transition data are
 * derived from unicode-linebreak 0.1.5 by Axel Forsman (Apache-2.0, see
 * LINEBREAK-LICENSE.txt). The state and scalar interface are native C99. */
static inline unsigned zx_lb15_property(uint32_t scalar) {
  if (scalar < 0x10000) {
    return zx_lb15_class[zx_lb15_index[scalar >> 6] + (scalar & 63)];
  }
  if (scalar >= 918016) {
    return 42; /* XX */
  }
  unsigned page = zx_lb15_index[1020 + (scalar >> 14)];
  unsigned block = zx_lb15_index[page + ((scalar >> 9) & 31)];
  unsigned base = zx_lb15_index[block + ((scalar >> 4) & 31)];
  return zx_lb15_class[base + (scalar & 15)];
}

enum { ZX_LB15_NONE, ZX_LB15_ALLOWED, ZX_LB15_MANDATORY };

/* Start with a zero byte. Feed one scalar at a time across arbitrary spans.
 * The result describes the position BEFORE this scalar. Append a mandatory end
 * only for nonempty input. Start a new state after the final span. */
static inline int zx_text_line15(uint8_t *state, uint32_t scalar) {
  unsigned row = *state & 63;
  unsigned previous = row && row <= 53 ? row - 1 : 44;
  unsigned prop = zx_lb15_property(scalar);
  unsigned step = zx_lb15_step[previous * 44 + prop];
  int after_joiner = *state & 128;
  *state = (uint8_t)(((step & 63) + 1) | (prop == 10 ? 128 : 0));
  if (step & 64) {
    return ZX_LB15_MANDATORY;
  }
  return (step & 128) && !after_joiner ? ZX_LB15_ALLOWED : ZX_LB15_NONE;
}
#endif
