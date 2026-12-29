#ifndef ZX_TEXT_ICU_UTF8_H
#define ZX_TEXT_ICU_UTF8_H
#include "ziran_text.h"

typedef int32_t UChar32;
#define U_SENTINEL (-1)
#define U8_IS_TRAIL(b) (((b) & 0xc0) == 0x80)

/* Consume the maximal well-formed prefix on error. A negative length
 * denotes NUL termination, and NUL can never be a continuation byte. */
static inline UChar32 zx_icu_next(const uint8_t *s, size_t available, size_t *used) {
  unsigned value;
  *used = 0;
  if (zx_text_utf8_next(s, available, used, &value) == ZX_TEXT_OK) return value;

  /* The core leaves the cursor at the lead on failure. Only three- and
   * four-byte sequences can have a valid partial tail. */
  *used = 1;
  unsigned count = zx_text_continuation_count(s[0]);
  if (count >= 2 && available >= 2 && s[1] >= zx_text_second_low(s[0]) &&
      s[1] <= zx_text_second_high(s[0])) {
    *used = 2;
    if (count == 3 && available >= 3 && U8_IS_TRAIL(s[2])) *used = 3;
  }
  return U_SENTINEL;
}

#define U8_NEXT(s, i, length, c) do {                                          \
  size_t zx_icu_used;                                                         \
  (c) = zx_icu_next((const uint8_t *)(s) + (i), (size_t)(length) - (i),       \
                    &zx_icu_used);                                            \
  (i) += zx_icu_used;                                                         \
} while (0)

/* The caller guarantees a complete, valid scalar. */
#define U8_NEXT_UNSAFE(s, i, c) U8_NEXT(s, i, -1, c)
#endif
