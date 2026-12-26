#ifndef ZIRAN_TEXT_H
#define ZIRAN_TEXT_H

#include <stddef.h>
#include <stdint.h>

static inline uint16_t zx_text_fold_ascii(uint16_t unit) {
  return unit >= 'A' && unit <= 'Z' ? unit + ('a' - 'A') : unit;
}

static inline unsigned zx_text_continuation_count(unsigned lead) {
  if (lead >= 0xc2 && lead <= 0xdf) {
    return 1;
  }
  if (lead >= 0xe0 && lead <= 0xef) {
    return 2;
  }
  if (lead >= 0xf0 && lead <= 0xf4) {
    return 3;
  }
  return 0;
}

static inline int zx_text_valid_scalar(unsigned code, unsigned count) {
  static const unsigned minimum[] = {0, 0x80, 0x800, 0x10000};
  return code >= minimum[count] && code <= 0x10ffff && (code < 0xd800 || code > 0xdfff);
}

/* Bounds of the byte after LEAD. They exclude overlong forms, surrogates and
 * numbers above 10FFFF; every later byte is 80 to BF. */
static inline unsigned zx_text_second_low(unsigned lead) {
  return lead == 0xe0 ? 0xa0 : lead == 0xf0 ? 0x90 : 0x80;
}

static inline unsigned zx_text_second_high(unsigned lead) {
  return lead == 0xed ? 0x9f : lead == 0xf4 ? 0x8f : 0xbf;
}

static inline int zx_text_is_pair(unsigned high, unsigned low) {
  return high >= 0xd800 && high <= 0xdbff && low >= 0xdc00 && low <= 0xdfff;
}

static inline unsigned zx_text_join_pair(unsigned high, unsigned low) {
  return 0x10000 + ((high - 0xd800) << 10) + (low - 0xdc00);
}

static inline size_t zx_text_utf8_width(unsigned code) {
  return code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
}

/* The bytes that encode CODE: the first of WIDTH bytes, and the later one that
 * holds the six bits from SHIFT. Macros, as every character passes them. */
#define ZX_TEXT_UTF8_FIRST(code, width)                                                \
  (((0xff00u >> (width)) & 0xff) | ((code) >> (6 * ((width) - 1))))
#define ZX_TEXT_UTF8_LATER(code, shift) (0x80 | (((code) >> (shift)) & 63))

static inline size_t zx_text_utf8_sequence(unsigned code, unsigned char *out) {
  if (code < 0x80) {
    out[0] = (unsigned char)code;
    return 1;
  }
  unsigned width = (unsigned)zx_text_utf8_width(code);
  out[0] = (unsigned char)ZX_TEXT_UTF8_FIRST(code, width);
  for (unsigned i = 1; i < width; i++) {
    out[i] = (unsigned char)ZX_TEXT_UTF8_LATER(code, 6 * (width - 1 - i));
  }
  return width;
}

/* The two units of a CODE above FFFF. */
static inline unsigned zx_text_high_unit(unsigned code) {
  return 0xd800 | ((code - 0x10000) >> 10);
}

static inline unsigned zx_text_low_unit(unsigned code) {
  return 0xdc00 | (code & 0x3ff);
}

static inline size_t zx_text_utf16_sequence(unsigned code, uint16_t *out) {
  if (code < 0x10000) {
    out[0] = (uint16_t)code;
    return 1;
  }
  out[0] = (uint16_t)zx_text_high_unit(code);
  out[1] = (uint16_t)zx_text_low_unit(code);
  return 2;
}

/* How a conversion ended. READ and WRITTEN count units of the input and output,
 * and both stop before the character that caused a status other than OK:
 *   INVALID  the input at READ is no text
 *   SPLIT    the input ends within a character: pass its rest with more input
 *   FULL     the character does not fit: continue at READ with a new output
 * Nothing is replaced and no NUL is added. Without an output (NULL) the text is
 * checked and WRITTEN is the size it needs. */
typedef enum { ZX_TEXT_OK, ZX_TEXT_INVALID, ZX_TEXT_SPLIT, ZX_TEXT_FULL } ZxTextStatus;

typedef struct {
  ZxTextStatus status;
  size_t read, written;
} ZxTextResult;

/* The character at AT, which moves past it only when it is complete. */
static inline ZxTextStatus zx_text_utf8_next(const unsigned char *bytes, size_t length,
                                             size_t *at, unsigned *code) {
  unsigned lead = bytes[*at];
  if (lead < 0x80) {
    *code = lead;
    ++*at;
    return ZX_TEXT_OK;
  }
  unsigned following = zx_text_continuation_count(lead);
  if (!following) {
    return ZX_TEXT_INVALID;
  }
  unsigned value = lead & (0x7f >> (following + 1));
  unsigned low = zx_text_second_low(lead), high = zx_text_second_high(lead);
  for (unsigned i = 1; i <= following; i++) {
    if (i >= length - *at) {
      return ZX_TEXT_SPLIT;
    }
    unsigned next = bytes[*at + i];
    if (next < low || next > high) {
      return ZX_TEXT_INVALID;
    }
    value = (value << 6) | (next & 63);
    low = 0x80;
    high = 0xbf;
  }
  *code = value;
  *at += following + 1;
  return ZX_TEXT_OK;
}

/* Strict UTF-8 validation. Overlong sequences and surrogate encodings fail. */
static inline int zx_text_utf8_valid(const unsigned char *bytes, size_t length) {
  unsigned code;
  for (size_t at = 0; at < length;) {
    if (zx_text_utf8_next(bytes, length, &at, &code) != ZX_TEXT_OK) {
      return 0;
    }
  }
  return 1;
}

static inline ZxTextResult zx_text_utf8_to_utf16(const char *text, size_t length,
                                                 uint16_t *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    uint16_t units[2];
    unsigned code;
    size_t next = result.read;
    result.status =
        zx_text_utf8_next((const unsigned char *)text, length, &next, &code);
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    size_t count = zx_text_utf16_sequence(code, units);
    if (out) {
      if (count > capacity - result.written) {
        result.status = ZX_TEXT_FULL;
        break;
      }
      out[result.written] = units[0];
      if (count == 2) {
        out[result.written + 1] = units[1];
      }
    }
    result.written += count;
    result.read = next;
  }
  return result;
}

/* One character of FIRST and, after a high surrogate, SECOND. HAS_SECOND is 0 at
 * the end of the input. COUNT receives the units used. */
static inline ZxTextStatus zx_text_utf16_pair(unsigned first, unsigned second,
                                              int has_second, unsigned *code,
                                              size_t *count) {
  *count = 1;
  *code = first;
  if (first < 0xd800 || first > 0xdfff) {
    return ZX_TEXT_OK;
  }
  if (first > 0xdbff) {
    return ZX_TEXT_INVALID;
  }
  if (!has_second) {
    return ZX_TEXT_SPLIT;
  }
  if (!zx_text_is_pair(first, second)) {
    return ZX_TEXT_INVALID;
  }
  *code = zx_text_join_pair(first, second);
  *count = 2;
  return ZX_TEXT_OK;
}

/* Store CODE as UTF-8. Returns FULL, storing nothing, when it does not fit. */
static inline ZxTextStatus zx_text_utf8_put(unsigned code, char *out, size_t capacity,
                                            size_t *written) {
  size_t width = zx_text_utf8_width(code);
  if (out) {
    if (width > capacity - *written) {
      return ZX_TEXT_FULL;
    }
    zx_text_utf8_sequence(code, (unsigned char *)out + *written);
  }
  *written += width;
  return ZX_TEXT_OK;
}

static inline ZxTextResult zx_text_utf16_to_utf8(const uint16_t *text, size_t length,
                                                 char *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    unsigned code;
    size_t count;
    int more = length - result.read > 1;
    result.status = zx_text_utf16_pair(
        text[result.read], more ? text[result.read + 1] : 0, more, &code, &count);
    if (result.status == ZX_TEXT_OK) {
      result.status = zx_text_utf8_put(code, out, capacity, &result.written);
    }
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    result.read += count;
  }
  return result;
}

/* The same for wchar_t: UTF-16 where it has two bytes, as on Windows, and one
 * code point per unit elsewhere. */
/* Native-endian UTF-32 scalar buffers. Never split a scalar on a short write. */
static inline ZxTextResult zx_text_utf8_to_utf32(const char *text, size_t length,
                                                 uint32_t *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    unsigned code;
    size_t next = result.read;
    result.status =
        zx_text_utf8_next((const unsigned char *)text, length, &next, &code);
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    if (out) {
      if (result.written == capacity) {
        result.status = ZX_TEXT_FULL;
        break;
      }
      out[result.written] = code;
    }
    result.written++;
    result.read = next;
  }
  return result;
}

static inline ZxTextResult zx_text_utf32_to_utf8(const uint32_t *text, size_t length,
                                                 char *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    uint32_t code = text[result.read];
    if (code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff)) {
      result.status = ZX_TEXT_INVALID;
      break;
    }
    result.status = zx_text_utf8_put(code, out, capacity, &result.written);
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    result.read++;
  }
  return result;
}

static inline ZxTextResult zx_text_utf8_to_wide(const char *text, size_t length,
                                                wchar_t *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    unsigned code;
    size_t next = result.read;
    result.status =
        zx_text_utf8_next((const unsigned char *)text, length, &next, &code);
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    size_t count = sizeof(wchar_t) == 2 && code > 0xffff ? 2 : 1;
    if (out) {
      if (count > capacity - result.written) {
        result.status = ZX_TEXT_FULL;
        break;
      }
      if (count == 2) {
        uint16_t units[2];
        zx_text_utf16_sequence(code, units);
        out[result.written] = (wchar_t)units[0];
        out[result.written + 1] = (wchar_t)units[1];
      } else {
        out[result.written] = (wchar_t)code;
      }
    }
    result.written += count;
    result.read = next;
  }
  return result;
}

static inline ZxTextResult zx_text_wide_to_utf8(const wchar_t *text, size_t length,
                                                char *out, size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  while (result.read < length) {
    unsigned code;
    size_t count = 1;
    if (sizeof(wchar_t) == 2) {
      int more = length - result.read > 1;
      result.status = zx_text_utf16_pair((uint16_t)text[result.read],
                                         more ? (uint16_t)text[result.read + 1] : 0,
                                         more, &code, &count);
    } else {
      code = (unsigned)text[result.read];
      result.status = code <= 0x10ffff && (code < 0xd800 || code > 0xdfff)
                          ? ZX_TEXT_OK
                          : ZX_TEXT_INVALID;
    }
    if (result.status == ZX_TEXT_OK) {
      result.status = zx_text_utf8_put(code, out, capacity, &result.written);
    }
    if (result.status != ZX_TEXT_OK) {
      break;
    }
    result.read += count;
  }
  return result;
}

#endif
