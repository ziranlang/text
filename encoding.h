#ifndef ZIRAN_TEXT_ENCODING_H
#define ZIRAN_TEXT_ENCODING_H
#include <stddef.h>
#include <ziran_value.h>

/* Advance over a pair atomically. Leave lone surrogates visible so callers can
 * choose between rejecting malformed URLs and replacing invalid input. */
static inline unsigned zx_text_scalar(zx_value text, double *at, double length) {
  unsigned code = (unsigned)zxv_char_code(text, (*at)++);
  if (code >= 0xd800 && code <= 0xdfff) {
    unsigned next = *at < length ? (unsigned)zxv_char_code(text, *at) : 0;
    if (code <= 0xdbff && next >= 0xdc00 && next <= 0xdfff) {
      code = 0x10000 + ((code - 0xd800) << 10) + (next - 0xdc00);
      (*at)++;
    }
  }
  return code;
}

static inline size_t zx_text_utf8_width(unsigned code) {
  return code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
}

static inline size_t zx_text_utf8_sequence(unsigned code, unsigned char *out) {
  if (code < 0x80) {
    out[0] = (unsigned char)code;
    return 1;
  }
  size_t width = zx_text_utf8_width(code);
  for (size_t i = width - 1; i > 0; i--) {
    out[i] = (unsigned char)(0x80 | (code & 63));
    code >>= 6;
  }
  out[0] = (unsigned char)(((0xffu << (8 - width)) & 0xffu) | code);
  return width;
}

static inline zx_value zx_text_utf8_bytes(zx_value text) {
  zx_value result = zxv_array();
  double length = zxv_length(text), out = 0;
  for (double at = 0; at < length;) {
    double unit = zxv_char_code(text, at);
    if (unit < 128) {
      zxv_set(result, zxv_number(out++), zxv_number(unit));
      at++;
      continue;
    }
    unsigned char bytes[4];
    unsigned scalar = zx_text_scalar(text, &at, length);
    if (scalar >= 0xd800 && scalar <= 0xdfff) {
      scalar = 0xfffd;
    }
    size_t count = zx_text_utf8_sequence(scalar, bytes);
    for (size_t i = 0; i < count; i++) {
      zxv_set(result, zxv_number(out++), zxv_number(bytes[i]));
    }
  }
  return result;
}

#endif
