#ifndef ZIRAN_TEXT_GRAPHEME16_H
#define ZIRAN_TEXT_GRAPHEME16_H

#include "grapheme16-data.h"

/* Unicode 16.0 UAX #29. Bits 4 and 5 mark InCB Extend and Linker. */
static inline unsigned zx_g16_property(uint32_t c) {
  return c > 0x10ffff ? ZX_G16_Any
                      : zx_g16_properties[256u * zx_g16_page[c >> 8] + (c & 255)];
}

/* The low five bits store the preceding class plus one. Other bits track
 * odd RI parity, emoji Extend* and ZWJ, and Indic consonants and linkers. */
enum {
  ZX_G16_ODD = 32,
  ZX_G16_PICT = 64,
  ZX_G16_JOIN = 128,
  ZX_G16_BASE = 256,
  ZX_G16_LINK = 512
};

static inline int zx_g16_control(unsigned p) {
  return p == ZX_G16_CR || p == ZX_G16_LF || p == ZX_G16_Control;
}

static inline int zx_g16_break(unsigned state, unsigned b, int extended) {
  if (!state) {
    return 1;
  }
  unsigned a = (state & 31) - 1;
  if (a == ZX_G16_CR && b == ZX_G16_LF) {
    return 0;
  }
  if (zx_g16_control(a) || zx_g16_control(b)) {
    return 1;
  }
  if (a == ZX_G16_L &&
      (b == ZX_G16_L || b == ZX_G16_V || b == ZX_G16_LV || b == ZX_G16_LVT)) {
    return 0;
  }
  if ((a == ZX_G16_LV || a == ZX_G16_V) && (b == ZX_G16_V || b == ZX_G16_T)) {
    return 0;
  }
  if ((a == ZX_G16_LVT || a == ZX_G16_T) && b == ZX_G16_T) {
    return 0;
  }
  if (b == ZX_G16_Extend || b == ZX_G16_ZWJ) {
    return 0;
  }
  if (extended && (a == ZX_G16_Prepend || b == ZX_G16_SpacingMark)) {
    return 0;
  }
  if (extended && b == ZX_G16_InCB_Consonant && (state & ZX_G16_LINK)) {
    return 0;
  }
  if (b == ZX_G16_Extended_Pictographic && (state & ZX_G16_JOIN)) {
    return 0;
  }
  return !(b == ZX_G16_Regional_Indicator && (state & ZX_G16_ODD));
}

/* Initialize state to zero. Returns 1 before the first scalar of each
 * cluster, including the first nonempty input. No end sentinel is needed. */
static inline int zx_text_grapheme16(uint16_t *state, uint32_t scalar, int extended) {
  unsigned p = zx_g16_property(scalar), b = p & 15, prev = *state, next = b + 1;
  if (b == ZX_G16_Regional_Indicator && !(prev & ZX_G16_ODD)) {
    next |= ZX_G16_ODD;
  }
  if (b == ZX_G16_Extended_Pictographic ||
      (b == ZX_G16_Extend && (prev & ZX_G16_PICT))) {
    next |= ZX_G16_PICT;
  }
  if (b == ZX_G16_ZWJ && (prev & ZX_G16_PICT)) {
    next |= ZX_G16_JOIN;
  }
  if (b == ZX_G16_InCB_Consonant) {
    next |= ZX_G16_BASE;
  } else if ((p & 32) && (prev & ZX_G16_BASE)) {
    next |= ZX_G16_BASE | ZX_G16_LINK;
  } else if (p & 16) {
    next |= prev & (ZX_G16_BASE | ZX_G16_LINK);
  }
  *state = (uint16_t)next;
  return zx_g16_break(prev, b, extended);
}
#endif
