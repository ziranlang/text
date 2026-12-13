#ifndef ZIRAN_TEXT_CELLS_H
#define ZIRAN_TEXT_CELLS_H
#include "unicode.h"

/* xterm stores the join bit and cell width in the three low bits. The
 * remaining bits keep just enough context for the next scalar. */
enum {
  ZX_TEXT_JOIN = 1,
  ZX_TEXT_PICTURE = 8,
  ZX_TEXT_AFTER_ZWJ = 16,
  ZX_TEXT_REGIONAL = 32,
  ZX_TEXT_KEY = 64
};

static inline unsigned zx_text_cell_width(unsigned c, int ambiguous_wide) {
  if (c < 0x7f) {
    return c >= 0x20;
  }
  if (c < 0xa0 || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff) ||
      zx_text_is_combining(c)) {
    return 0;
  }
  return zx_text_is_wide(c) || (ambiguous_wide && zx_text_is_ambiguous(c)) ? 2 : 1;
}

static inline unsigned zx_text_properties(unsigned c, unsigned previous,
                                          int ambiguous_wide) {
  unsigned width = zx_text_cell_width(c, ambiguous_wide);
  unsigned prior = (previous >> 1) & 3;
  if (!width) {
    if (!prior || c < 0xa0 || c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff)) {
      return 0;
    }
    if (c == 0x200d && (previous & ZX_TEXT_PICTURE)) {
      return ZX_TEXT_AFTER_ZWJ | (prior << 1) | ZX_TEXT_JOIN;
    }
    if ((c == 0xfe0f && (previous & ZX_TEXT_PICTURE)) ||
        (c == 0x20e3 && (previous & ZX_TEXT_KEY))) {
      return ZX_TEXT_PICTURE | (2 << 1) | ZX_TEXT_JOIN;
    }
    return previous | ZX_TEXT_JOIN;
  }
  if (c >= 0x1f1e6 && c <= 0x1f1ff) {
    return (2 << 1) | ((previous & ZX_TEXT_REGIONAL) ? ZX_TEXT_JOIN : ZX_TEXT_REGIONAL);
  }
  /* A skin tone recolors the preceding emoji. Alone it is a wide swatch. */
  if (c >= 0x1f3fb && c <= 0x1f3ff && (previous & ZX_TEXT_PICTURE)) {
    return ZX_TEXT_PICTURE | (2 << 1) | ZX_TEXT_JOIN;
  }
  if (c == '#' || c == '*' || (c >= '0' && c <= '9')) {
    return ZX_TEXT_KEY | (width << 1);
  }
  if (c >= 0xa9 && zx_text_is_pictographic(c)) {
    if (previous & ZX_TEXT_AFTER_ZWJ) {
      return ZX_TEXT_PICTURE | (2 << 1) | ZX_TEXT_JOIN;
    }
    return ZX_TEXT_PICTURE | (width << 1);
  }
  return width << 1;
}
#endif
