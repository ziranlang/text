#ifndef ZIRAN_WEB_MULTIBYTE_H
#define ZIRAN_WEB_MULTIBYTE_H

#include "charset.h"
#include "ziran_text.h"
#include "web_multibyte_data.h"

static const ZxCharsetTable zx_web_big5 = {"Big5", ZX_CHARSET_BIG5, web_big5, NULL,
                                           NULL,   126 * 157,       false};
static const ZxCharsetTable zx_web_korean = {"EUC-KR", ZX_CHARSET_EUC, web_euc_kr, NULL,
                                             NULL,     126 * 190,      false};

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
  if (!strcmp(name, "Big5") || !strcmp(name, "EUC-KR")) {
    memset(set, 0, sizeof *set);
    set->set = !strcmp(name, "Big5") ? &zx_web_big5 : &zx_web_korean;
    set->codes = malloc((size_t)set->set->size * sizeof *set->codes);
    if (!set->codes ||
        !zx_charset_unpack(set->set->table, NULL, set->codes, set->set->size)) {
      zx_charset_close(set);
      return false;
    }
    return true;
  }
  return false;
}

/* Each input is a complete buffer. Stop at the first invalid or truncated
 * sequence, or before a scalar that does not fit. A real U+FFFD is valid. */
static inline bool zx_web_multi_utf8(const ZxCharset *set, const unsigned char *src,
                                     size_t length, unsigned char *out, size_t capacity,
                                     size_t *written) {
  *written = 0;
  /* A regular ICU EUC-KR table has only 94 columns. */
  if (set->set->form == ZX_CHARSET_EUC && set->set->size != 126 * 190) {
    return false;
  }
  size_t at = 0;
  while (at < length) {
    const unsigned char *start = src + at;
    unsigned lead = *start;
    unsigned code = lead;
    unsigned mark = 0;
    int n = 1;
    if (lead >= 128 &&
        (set->set->form == ZX_CHARSET_BIG5 || set->set->form == ZX_CHARSET_EUC)) {
      if (lead < 0x81 || lead > 0xfe || length - at < 2) {
        return false;
      }
      n = 2;
      int trail = start[1];
      if (set->set->form == ZX_CHARSET_BIG5) {
        int cell = zx_charset_trail(trail, 0xa1, 0xfe);
        if (cell < 0) {
          return false;
        }
        unsigned pointer = (lead - 0x81) * 157 + (unsigned)cell;
        code = set->codes[pointer];
        /* Four Big5 pointers represent two Unicode scalars each. */
        if (pointer == 1133 || pointer == 1135 || pointer == 1164 || pointer == 1166) {
          code = pointer < 1164 ? 0xca : 0xea;
          mark = pointer == 1133 || pointer == 1164 ? 0x304 : 0x30c;
        } else if (code >= 0x10000) {
          code += 0x10000;
        }
      } else {
        if (trail < 0x41 || trail > 0xfe) {
          return false;
        }
        code = set->codes[(lead - 0x81) * 190 + (unsigned)(trail - 0x41)];
      }
      if (!code) {
        return false;
      }
    } else if (lead >= 128 &&
               !(lead == 128 && set->set->form == ZX_CHARSET_SHIFT_JIS)) {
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
    if (zx_text_utf8_width(code) + (mark ? 2 : 0) > capacity - *written) {
      return false;
    }
    *written += zx_text_utf8_sequence(code, out + *written);
    if (mark) {
      *written += zx_text_utf8_sequence(mark, out + *written);
    }
    at += (size_t)n;
  }
  return true;
}
#endif
