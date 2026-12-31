#ifndef ZIRAN_TEXT_UNICODE_INPUT_H
#define ZIRAN_TEXT_UNICODE_INPUT_H

#include "ziran_text.h"

/* Classify a complete byte stream without guessing a legacy encoding.
 * A signature identifies the encoding even if the payload is malformed.
 * Unmarked ASCII and empty input are valid UTF-8. */
typedef enum {
  ZX_INPUT_UNKNOWN,
  ZX_INPUT_UTF8,
  ZX_INPUT_UTF8_INVALID,
  ZX_INPUT_UTF16_LE,
  ZX_INPUT_UTF16_BE
} ZxUnicodeInput;

static inline ZxUnicodeInput zx_unicode_input(const unsigned char *src, size_t length) {
  if (length >= 2) {
    if (src[0] == 0xff && src[1] == 0xfe) {
      return ZX_INPUT_UTF16_LE;
    }
    if (src[0] == 0xfe && src[1] == 0xff) {
      return ZX_INPUT_UTF16_BE;
    }
  }
  if (zx_text_utf8_valid(src, length)) {
    return ZX_INPUT_UTF8;
  }
  if (length >= 3 && src[0] == 0xef && src[1] == 0xbb && src[2] == 0xbf) {
    return ZX_INPUT_UTF8_INVALID;
  }
  return ZX_INPUT_UNKNOWN;
}

static inline unsigned zx_input_unit(const unsigned char *p, ZxUnicodeInput order) {
  return order == ZX_INPUT_UTF16_BE ? (p[0] << 8) | p[1] : (p[1] << 8) | p[0];
}

/* Decode unaligned UTF-16 bytes in the specified order. The caller chooses
 * whether to skip the signature. Both offsets count bytes. */
static inline ZxTextResult zx_input_utf16(const unsigned char *src, size_t length,
                                          ZxUnicodeInput order, char *out,
                                          size_t capacity) {
  ZxTextResult result = {ZX_TEXT_OK, 0, 0};
  if (order != ZX_INPUT_UTF16_LE && order != ZX_INPUT_UTF16_BE) {
    result.status = ZX_TEXT_INVALID;
    return result;
  }
  while (length - result.read >= 2) {
    unsigned first = zx_input_unit(src + result.read, order);
    int more = length - result.read >= 4;
    unsigned second = more ? zx_input_unit(src + result.read + 2, order) : 0;
    size_t units;
    unsigned code;
    result.status = zx_text_utf16_pair(first, second, more, &code, &units);
    if (result.status == ZX_TEXT_OK) {
      result.status = zx_text_utf8_put(code, out, capacity, &result.written);
    }
    if (result.status != ZX_TEXT_OK) {
      return result;
    }
    result.read += units * 2;
  }
  if (result.read != length) {
    result.status = ZX_TEXT_SPLIT;
  }
  return result;
}
#endif
