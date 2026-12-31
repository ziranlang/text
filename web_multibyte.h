#ifndef ZIRAN_WEB_MULTIBYTE_H
#define ZIRAN_WEB_MULTIBYTE_H

#include "charset.h"
#include "ziran_text.h"

/* Strict web decoding reuses ICU tables but differs at single-byte controls
 * and vendor extensions. GBK and gb18030 have the same decoder. */
static inline bool zx_web_multi_open(ZxCharset *set, const char *name) {
  if (!strcmp(name, "GBK") || !strcmp(name, "gb18030")) {
    return zx_charset_open(set, "GB18030");
  }
  if (!strcmp(name, "Shift_JIS")) {
    return zx_charset_open(set, "SHIFT_JIS");
  }
  if (!strcmp(name, "EUC-JP")) {
    return zx_charset_open(set, "EUC-JP");
  }
  return false;
}

/* Each input is a complete buffer. Stop at the first invalid or truncated
 * sequence, or before a scalar that does not fit. A real U+FFFD is valid. */
static inline bool zx_web_multi_utf8(const ZxCharset *set, const unsigned char *src,
                                     size_t length, unsigned char *out, size_t capacity,
                                     size_t *written) {
  *written = 0;
  size_t at = 0;
  while (at < length) {
    const unsigned char *start = src + at;
    unsigned lead = *start;
    unsigned code = lead;
    int n = 1;
    if (lead >= 128 && !(lead == 128 && set->set->form == ZX_CHARSET_SHIFT_JIS)) {
      if (set->set->form == ZX_CHARSET_EUC_JP) {
        /* Reject C1 controls and ICU's extra Roman numerals in row 83. */
        if ((lead < 0xa1 && lead != 0x8e && lead != 0x8f) ||
            (lead == 0x8f && length - at > 1 && start[1] == 0xf3)) {
          return false;
        }
      }
      int decoded = zx_charset_read(set, start, n);
      while (decoded == -1 && n < 4 && (size_t)n < length - at) {
        decoded = zx_charset_read(set, start, ++n);
      }
      if (decoded <= 0) {
        return false;
      }
      code = (unsigned)decoded;
    }
    if (zx_text_utf8_width(code) > capacity - *written) {
      return false;
    }
    *written += zx_text_utf8_sequence(code, out + *written);
    at += (size_t)n;
  }
  return true;
}
#endif
