#ifndef ZIRAN_WEB_SINGLE_H
#define ZIRAN_WEB_SINGLE_H

#include "charset.h"
#include "web_single_data.h"
#include "ziran_text.h"

/* Single-byte indexes from the Encoding Standard. Accept canonical names, not
 * labels. Keep the ICU converter tables unchanged for non-web consumers. */
typedef struct {
  const char *name;
  const char *packed;
} ZxWebSingleIndex;

static const ZxWebSingleIndex zx_web_single_indexes[] = {
    {"IBM866", web_charset_ibm866},
    {"ISO-8859-10", charset_iso_8859_10},
    {"ISO-8859-13", charset_iso_8859_13},
    {"ISO-8859-14", charset_iso_8859_14},
    {"ISO-8859-15", charset_iso_8859_15},
    {"ISO-8859-16", charset_iso_8859_16},
    {"ISO-8859-2", charset_iso_8859_2},
    {"ISO-8859-3", charset_iso_8859_3},
    {"ISO-8859-4", charset_iso_8859_4},
    {"ISO-8859-5", charset_iso_8859_5},
    {"ISO-8859-6", charset_iso_8859_6},
    {"ISO-8859-7", charset_iso_8859_7},
    {"ISO-8859-8", charset_iso_8859_8},
    {"ISO-8859-8-I", charset_iso_8859_8},
    {"KOI8-R", charset_koi8_r},
    {"KOI8-U", charset_koi8_u},
    {"macintosh", web_charset_macintosh},
    {"windows-1250", charset_windows_1250},
    {"windows-1251", charset_windows_1251},
    {"windows-1252", charset_windows_1252},
    {"windows-1253", charset_windows_1253},
    {"windows-1254", charset_windows_1254},
    {"windows-1255", charset_windows_1255},
    {"windows-1256", charset_windows_1256},
    {"windows-1257", charset_windows_1257},
    {"windows-1258", charset_windows_1258},
    {"windows-874", web_charset_windows_874},
    {"x-mac-cyrillic", web_charset_x_mac_cyrillic},
};

/* Return false for an unknown name. A zero in the high half is unassigned. */
static inline bool zx_web_single_open(const char *name, uint32_t high[128]) {
  for (size_t i = 0; i < sizeof zx_web_single_indexes / sizeof *zx_web_single_indexes;
       i++) {
    const ZxWebSingleIndex *index = &zx_web_single_indexes[i];
    if (strcmp(name, index->name)) {
      continue;
    }
    if (!zx_charset_unpack(index->packed, NULL, high, 128)) {
      return false;
    }
    if (!strcmp(name, "KOI8-U")) {
      high[0xae - 128] = 0x045e;
      high[0xbe - 128] = 0x040e;
    } else if (!strcmp(name, "windows-1253")) {
      high[0xaa - 128] = 0;
    } else if (!strcmp(name, "windows-1255")) {
      high[0xca - 128] = 0x05ba;
    }
    return true;
  }
  return false;
}

/* Strict conversion. Input and output must not overlap. On error, written is
 * the number of complete UTF-8 bytes before the unassigned byte or short write. */
static inline bool zx_web_single_utf8(const uint32_t high[128],
                                      const unsigned char *src, size_t length,
                                      unsigned char *out, size_t capacity,
                                      size_t *written) {
  *written = 0;
  for (size_t i = 0; i < length; i++) {
    unsigned byte = src[i];
    unsigned code = byte < 128 ? byte : high[byte - 128];
    if ((byte && !code) || zx_text_utf8_width(code) > capacity - *written) {
      return false;
    }
    *written += zx_text_utf8_sequence(code, out + *written);
  }
  return true;
}
#endif
