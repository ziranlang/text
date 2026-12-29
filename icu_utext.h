#ifndef ZX_TEXT_ICU_UTEXT_H
#define ZX_TEXT_ICU_UTEXT_H
#include "icu_types.h"
#include <stdlib.h>
#include <string.h>

/* The UTF-8 provider borrows the bytes, even when it owns the wrapper. */
typedef struct UText {
  const char *bytes;
  int64_t length;
  UBool owned;
} UText;

#define UTEXT_INITIALIZER {NULL, 0, 0}

static inline UText *utext_openUTF8(UText *ut, const char *s, int64_t length,
                                    UErrorCode *status) {
  if (U_FAILURE(*status)) {
    return NULL;
  }
  if (!s || length < -1) {
    *status = U_ILLEGAL_ARGUMENT_ERROR;
    return NULL;
  }
  if (!ut) {
    ut = malloc(sizeof *ut);
    if (!ut) {
      *status = U_MEMORY_ALLOCATION_ERROR;
      return NULL;
    }
    ut->owned = 1;
  }
  ut->bytes = s;
  ut->length = length == -1 ? (int64_t)strlen(s) : length;
  return ut;
}

static inline int64_t utext_nativeLength(UText *ut) {
  return ut->length;
}

static inline UText *utext_close(UText *ut) {
  if (!ut) {
    return NULL;
  }
  if (ut->owned) {
    free(ut);
    return NULL;
  }
  ut->bytes = NULL;
  ut->length = 0;
  return ut;
}
#endif
