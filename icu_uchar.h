#ifndef ZX_TEXT_ICU_UCHAR_H
#define ZX_TEXT_ICU_UCHAR_H
#include "icu_utf8.h"
#include "standards.h"
#include "unicode.h"

typedef int8_t UBool;
#define U_FOLD_CASE_DEFAULT 0
#define U_FOLD_CASE_EXCLUDE_SPECIAL_I 1

static inline UChar32 u_foldCase(UChar32 c, uint32_t options) {
  /* Turkic overrides apply to simple folding too. U_TURKIC otherwise
   * uses full folding, which can return more than one scalar. */
  if (options & 0xff) {
    if (c == 0x49) return 0x131;
    if (c == 0x130) return 0x69;
  }
  if (c < 0) return c;
  if (c < 128) return zx_text_fold_ascii(c);
  uint32_t input = c, output;
  zx_unicode_transform(&input, 1, U_SIMPLE, &output);
  return output;
}

static inline UBool u_isUWhiteSpace(UChar32 c) {
  return zx_text_is_space(c);
}
#endif
