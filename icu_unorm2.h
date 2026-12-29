#ifndef ZX_TEXT_ICU_UNORM2_H
#define ZX_TEXT_ICU_UNORM2_H
#include "icu_types.h"
#include "standards.h"

typedef struct UNormalizer2 {
  int mode;
} UNormalizer2;

static const UNormalizer2 zx_icu_nfkd = {U_NFKD};

static inline const UNormalizer2 *unorm2_getNFKDInstance(UErrorCode *status) {
  return U_FAILURE(*status) ? NULL : &zx_icu_nfkd;
}

static inline int32_t unorm2_getDecomposition(const UNormalizer2 *norm, UChar32 c,
                                              UChar *dest, int32_t capacity,
                                              UErrorCode *status) {
  if (U_FAILURE(*status)) {
    return 0;
  }
  if (!norm || capacity < 0 || (!dest && capacity)) {
    *status = U_ILLEGAL_ARGUMENT_ERROR;
    return 0;
  }
  uint32_t input = c, scalars[18];
  size_t n = zx_unicode_transform(&input, 1, norm->mode, scalars);
  if (n == 1 && scalars[0] == input) {
    return -1;
  }
  UChar units[36];
  int32_t length = 0;
  for (size_t i = 0; i < n; ++i) {
    uint32_t v = scalars[i];
    if (v > 0xffff) {
      v -= 0x10000;
      units[length++] = 0xd800 + (v >> 10);
      v = 0xdc00 + (v & 1023);
    }
    units[length++] = v;
  }
  if (length > capacity) {
    *status = U_BUFFER_OVERFLOW_ERROR;
    return length;
  }
  for (int32_t i = 0; i < length; ++i) {
    dest[i] = units[i];
  }
  if (length == capacity) {
    *status = U_STRING_NOT_TERMINATED_WARNING;
  } else {
    dest[length] = 0;
    if (*status == U_STRING_NOT_TERMINATED_WARNING) {
      *status = U_ZERO_ERROR;
    }
  }
  return length;
}
#endif
