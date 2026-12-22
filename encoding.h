#ifndef ZIRAN_TEXT_ENCODING_H
#define ZIRAN_TEXT_ENCODING_H
#include "ziran_text.h"
#include <ziran_value.h>

/* Advance over a pair atomically. Leave lone surrogates visible so callers can
 * choose between rejecting malformed URLs and replacing invalid input. */
static inline unsigned zx_text_scalar(zx_value text, double *at, double length) {
  unsigned code = (unsigned)zxv_char_code(text, (*at)++);
  if (code >= 0xd800 && code <= 0xdbff && *at < length) {
    unsigned next = (unsigned)zxv_char_code(text, *at);
    if (next >= 0xdc00 && next <= 0xdfff) {
      (*at)++;
      return zx_text_join_pair(code, next);
    }
  }
  return code;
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
