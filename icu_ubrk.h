#ifndef ZX_TEXT_ICU_UBRK_H
#define ZX_TEXT_ICU_UBRK_H
#include "icu_utext.h"
#include "standards.h"

#define UBRK_DONE (-1)

typedef enum { UBRK_CHARACTER = 0 } UBreakIteratorType;

typedef struct UBreakIterator {
  int32_t *ends;
  int32_t count, cursor;
} UBreakIterator;

/* Keep native offsets alongside the scalar stream. ICU replaces each maximal
 * ill-formed UTF-8 subpart, but indexes the original bytes. UTF-16 indexes
 * code units, including lone surrogates. */
static inline void zx_icu_break_text(UBreakIterator *it, const char *bytes,
                                     const UChar *units, int32_t length,
                                     UErrorCode *status) {
  if ((size_t)length > SIZE_MAX / sizeof(uint32_t)) {
    *status = U_MEMORY_ALLOCATION_ERROR;
    return;
  }
  size_t cap = (size_t)length + 1;
  uint32_t *scalars = length ? malloc(length * sizeof *scalars) : NULL;
  int32_t *ends = length ? malloc(length * sizeof *ends) : NULL;
  unsigned char *breaks = malloc(cap);
  if (!breaks || (length && (!scalars || !ends))) {
    goto fail;
  }
  int32_t n = 0;
  for (int32_t i = 0; i < length;) {
    UChar32 c;
    if (bytes) {
      U8_NEXT(bytes, i, length, c);
      if (c < 0) {
        c = 0xfffd;
      }
    } else {
      c = units[i++];
      if (c >= 0xd800 && c <= 0xdbff && i < length && units[i] >= 0xdc00 &&
          units[i] <= 0xdfff) {
        c = 0x10000 + (c - 0xd800) * 1024 + units[i++] - 0xdc00;
      }
    }
    scalars[n] = c;
    ends[n++] = i;
  }
  if (!zx_unicode_breaks(scalars, n, U_GRAPHEME, breaks)) {
    goto fail;
  }
  free(it->ends);
  it->ends = ends;
  it->count = it->cursor = 0;
  for (int32_t i = 0; i < n; ++i) {
    if (breaks[i + 1]) {
      ends[it->count++] = ends[i];
    }
  }
  free(scalars);
  free(breaks);
  return;
fail:
  free(scalars);
  free(breaks);
  free(ends);
  *status = U_MEMORY_ALLOCATION_ERROR;
}

static inline void ubrk_setUText(UBreakIterator *it, UText *ut, UErrorCode *status) {
  if (U_FAILURE(*status)) {
    return;
  }
  if (!it || !ut || !ut->bytes) {
    *status = U_ILLEGAL_ARGUMENT_ERROR;
    return;
  }
  if (ut->length > INT32_MAX) {
    *status = U_INDEX_OUTOFBOUNDS_ERROR;
    return;
  }
  zx_icu_break_text(it, ut->bytes, NULL, (int32_t)ut->length, status);
}

static inline void ubrk_close(UBreakIterator *it) {
  if (it) {
    free(it->ends);
    free(it);
  }
}

static inline UBreakIterator *ubrk_open(UBreakIteratorType type, const char *locale,
                                        const UChar *text, int32_t length,
                                        UErrorCode *status) {
  (void)locale; /* Default extended grapheme clusters. */
  if (U_FAILURE(*status)) {
    return NULL;
  }
  if (type != UBRK_CHARACTER || length < -1 || (!text && length > 0)) {
    *status = U_ILLEGAL_ARGUMENT_ERROR;
    return NULL;
  }
  UBreakIterator *it = calloc(1, sizeof *it);
  if (!it) {
    *status = U_MEMORY_ALLOCATION_ERROR;
    return NULL;
  }
  if (text) {
    if (length == -1) {
      length = 0;
      while (text[length]) {
        ++length;
      }
    }
    zx_icu_break_text(it, NULL, text, length, status);
    if (U_FAILURE(*status)) {
      ubrk_close(it);
      return NULL;
    }
  }
  return it;
}

static inline int32_t ubrk_first(UBreakIterator *it) {
  it->cursor = 0;
  return 0;
}

static inline int32_t ubrk_current(const UBreakIterator *it) {
  return it->cursor ? it->ends[it->cursor - 1] : 0;
}

static inline int32_t ubrk_next(UBreakIterator *it) {
  if (it->cursor == it->count) {
    return UBRK_DONE;
  }
  return it->ends[it->cursor++];
}
#endif
