#ifndef ZIRAN_TEXT_WIDE_H
#define ZIRAN_TEXT_WIDE_H
#include "case.h"
#include "wide_data.h"

/* POSIX UTF-8 classes reserve digit for ASCII and include other decimal
 * digits in alpha. Non-breaking spaces are graphic, not separators. */
static inline int zx_text_wide_alpha(uint32_t c) {
  return zx_text_is_alphabetic(c) || (c >= 128 && zx_text_is_decimal(c));
}

static inline int zx_text_wide_space(uint32_t c) {
  return c != 0x85 && c != 0xa0 && c != 0x2007 && c != 0x202f && zx_text_is_space(c);
}

static inline int zx_text_wide_control(uint32_t c) {
  return c < 32 || (c >= 127 && c <= 159) || c == 0x2028 || c == 0x2029;
}

/* Full uppercasing can expand one character into several. A wide character
 * conversion uses only the UnicodeData simple mapping. */
static inline uint32_t zx_text_simple_upper(uint32_t c) {
  size_t low = 0, high = sizeof zx_text_upper_map / sizeof *zx_text_upper_map;
  while (low < high) {
    size_t mid = low + (high - low) / 2;
    if (c < zx_text_upper_map[mid].first) {
      high = mid;
    } else if (c > zx_text_upper_map[mid].last) {
      low = mid + 1;
    } else {
      return c + zx_text_upper_map[mid].delta;
    }
  }
  return c;
}
#endif
