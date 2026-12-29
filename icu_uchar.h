#ifndef ZX_TEXT_ICU_UCHAR_H
#define ZX_TEXT_ICU_UCHAR_H
#include "icu_types.h"
#include "standards.h"
#include "icu_properties.h"
#include "unicode.h"

#define U_FOLD_CASE_DEFAULT 0
#define U_FOLD_CASE_EXCLUDE_SPECIAL_I 1

static inline UChar32 u_foldCase(UChar32 c, uint32_t options) {
  /* Turkic overrides apply to simple folding too. U_TURKIC otherwise
   * uses full folding, which can return more than one scalar. */
  if (options & 0xff) {
    if (c == 0x49) {
      return 0x131;
    }
    if (c == 0x130) {
      return 0x69;
    }
  }
  if (c < 0) {
    return c;
  }
  if (c < 128) {
    return zx_text_fold_ascii(c);
  }
  uint32_t input = c, output;
  zx_unicode_transform(&input, 1, U_SIMPLE, &output);
  return output;
}

static inline UBool u_isUWhiteSpace(UChar32 c) {
  return zx_text_is_space(c);
}

/* Low five bits are ICU general category values. Derived properties also
 * include characters outside the corresponding letter categories. */
static inline unsigned zx_icu_props(UChar32 c) {
  if ((uint32_t)c > 0x10ffff) {
    return 0;
  }
  return u_prop(zx_icu_properties, sizeof(zx_icu_properties) / sizeof(uint32_t), c);
}

#define U_GET_GC_MASK(c) (1u << (zx_icu_props(c) & 31))
#define U_GC_N_MASK ((1u << 9) | (1u << 10) | (1u << 11))

static inline UBool u_isULowercase(UChar32 c) {
  return (zx_icu_props(c) & 32) != 0;
}

static inline UBool u_isUUppercase(UChar32 c) {
  return (zx_icu_props(c) & 64) != 0;
}

static inline UBool u_isUAlphabetic(UChar32 c) {
  return (zx_icu_props(c) & 128) != 0;
}

static inline UBool u_isalnum(UChar32 c) {
  unsigned category = zx_icu_props(c) & 31;
  return (category >= 1 && category <= 5) || category == 9;
}
#endif
