/* Unicode 15.1.0 full casing. Mapping data retain their Unicode licenses.
 * Extracted from ZX; no runtime or frontend dependencies. */
#ifndef ZIRAN_TEXT_CASE_H
#define ZIRAN_TEXT_CASE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "unicode_upper.h"
#include "unicode_lower.h"

static inline int zx_text_pair_at(const uint16_t *text, size_t length, size_t at) {
  return at + 1 < length && text[at] >= 0xd800 && text[at] <= 0xdbff &&
         text[at + 1] >= 0xdc00 && text[at + 1] <= 0xdfff;
}

static inline uint32_t zx_text_next_point(const uint16_t *text, size_t length,
                                          size_t *at) {
  uint32_t first = text[*at];
  if (zx_text_pair_at(text, length, *at)) {
    *at += 2;
    return 0x10000 + ((first - 0xd800) << 10) + text[*at - 1] - 0xdc00;
  }
  (*at)++;
  return first;
}

static inline int zx_text_case_property(const CaseRange *ranges, size_t count,
                                        uint32_t point) {
  size_t low = 0;
  while (low < count) {
    size_t mid = low + (count - low) / 2;
    if (ranges[mid].last < point) {
      low = mid + 1;
    } else if (ranges[mid].first > point) {
      count = mid;
    } else {
      return 1;
    }
  }
  return 0;
}

#define CASE_HAS(prop, point)                                                          \
  zx_text_case_property(unicode_##prop,                                                \
                        sizeof unicode_##prop / sizeof *unicode_##prop, point)

static inline int zx_text_following_cased(const uint16_t *text, size_t length,
                                          size_t at) {
  while (at < length) {
    uint32_t point = zx_text_next_point(text, length, &at);
    if (!CASE_HAS(case_ignorable, point)) {
      return CASE_HAS(cased, point);
    }
  }
  return 0;
}

/* A base letter or a class-230 combining mark ends both dot contexts. */
static inline uint32_t zx_text_following_above(const uint16_t *text, size_t length,
                                               size_t at) {
  while (at < length) {
    uint32_t point = zx_text_next_point(text, length, &at);
    if (CASE_HAS(above, point)) {
      return point;
    }
    if (!CASE_HAS(nonzero, point)) {
      break;
    }
  }
  return 0;
}

static inline uint32_t zx_text_simple_lower(uint32_t point) {
  size_t low = 0, high = sizeof unicode_lower / sizeof *unicode_lower;
  while (low < high) {
    size_t mid = low + (high - low) / 2;
    if (unicode_lower[mid].last < point) {
      low = mid + 1;
    } else if (unicode_lower[mid].first > point) {
      high = mid;
    } else {
      return (point - unicode_lower[mid].first) % unicode_lower[mid].step
                 ? point
                 : point + unicode_lower[mid].delta;
    }
  }
  return point;
}

static inline size_t zx_text_write_case(uint16_t *out, uint32_t point, int upper) {
  if (upper) {
    size_t low = 0, high = sizeof unicode_upper / sizeof *unicode_upper;
    while (low < high) {
      size_t mid = low + (high - low) / 2;
      if (unicode_upper[mid].point < point) {
        low = mid + 1;
      } else if (unicode_upper[mid].point > point) {
        high = mid;
      } else {
        size_t n = unicode_upper[mid].length;
        memcpy(out, unicode_upper[mid].units, n * sizeof *out);
        return n;
      }
    }
  } else {
    point = zx_text_simple_lower(point);
  }
  if (point > 0xffff) {
    out[0] = 0xd800 + ((point - 0x10000) >> 10);
    out[1] = 0xdc00 + ((point - 0x10000) & 0x3ff);
    return 2;
  }
  out[0] = (uint16_t)point;
  return 1;
}

enum { ZX_TEXT_CASE_DEFAULT, ZX_TEXT_CASE_TURKIC, ZX_TEXT_CASE_LITHUANIAN };

/* Caller provides at least 3 * length output units. Lone UTF-16 surrogates
 * are preserved. Context is always read from the original input. Language
 * selects Unicode special casing, independently of locale parsing. */
static inline size_t zx_text_case_utf16(const uint16_t *text, size_t length,
                                        uint16_t *units, int upper, int language) {
  size_t used = 0;
  int preceded_by_cased = 0;
  uint32_t base = 0;
  for (size_t i = 0; i < length;) {
    uint32_t point = zx_text_next_point(text, length, &i);
    if (!upper && point == 0x3a3 && preceded_by_cased &&
        !zx_text_following_cased(text, length, i)) {
      units[used++] = 0x3c2;
    } else if (language == ZX_TEXT_CASE_TURKIC && upper && point == 'i') {
      units[used++] = 0x130;
    } else if (language == ZX_TEXT_CASE_TURKIC && !upper && point == 'I' &&
               zx_text_following_above(text, length, i) != 0x307) {
      units[used++] = 0x131;
    } else if (point == 0x307 &&
               ((language == ZX_TEXT_CASE_TURKIC && !upper && base == 'I') ||
                (language == ZX_TEXT_CASE_LITHUANIAN && upper &&
                 CASE_HAS(soft_dotted, base)))) {
      /* The uppercase or lowercase form already supplies the dot. */
    } else if (!upper && point == 0x130) {
      units[used++] = 'i';
      if (language != ZX_TEXT_CASE_TURKIC) {
        units[used++] = 0x307;
      }
    } else if (language == ZX_TEXT_CASE_LITHUANIAN && !upper &&
               (point == 0xcc || point == 0xcd || point == 0x128)) {
      units[used++] = 'i';
      units[used++] = 0x307;
      units[used++] = point == 0xcc ? 0x300 : point == 0xcd ? 0x301 : 0x303;
    } else {
      used += zx_text_write_case(units + used, point, upper);
      if (language == ZX_TEXT_CASE_LITHUANIAN && !upper &&
          (point == 'I' || point == 'J' || point == 0x12e) &&
          zx_text_following_above(text, length, i)) {
        units[used++] = 0x307;
      }
    }
    if (!upper && !CASE_HAS(case_ignorable, point)) {
      preceded_by_cased = CASE_HAS(cased, point);
    }
    if (language != ZX_TEXT_CASE_DEFAULT &&
        (!CASE_HAS(nonzero, point) || CASE_HAS(above, point))) {
      base = point;
    }
  }
  return used;
}

#undef CASE_HAS

#endif
