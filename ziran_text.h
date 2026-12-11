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

/* Strict UTF-8 validation. Overlong sequences and surrogate encodings fail. */
static inline int zx_text_utf8_valid(const unsigned char *bytes, size_t length) {
  for (size_t at = 0; at < length;) {
    unsigned code = bytes[at++];
    if (code < 0x80) {
      continue;
    }
    unsigned following = zx_text_continuation_count(code);
    if (!following || following > length - at) {
      return 0;
    }
    code &= 0x7f >> (following + 1);
    for (unsigned i = 0; i < following; i++) {
      unsigned next = bytes[at++];
      if (next < 0x80 || next > 0xbf) {
        return 0;
      }
      code = (code << 6) | (next & 0x3f);
    }
    if (!zx_text_valid_scalar(code, following)) {
      return 0;
    }
  }
  return 1;
}

#endif
