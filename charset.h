#ifndef ZIRAN_TEXT_CHARSET_H
#define ZIRAN_TEXT_CHARSET_H

#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Streaming conversion between Unicode and the character sets that predate it.
 * Every set keeps ASCII. A decoder accepts input split at any byte. Malformed
 * and unassigned input becomes U+FFFD, and an ASCII byte after an unfinished
 * character is always read again as itself, so a control is never swallowed. */

typedef enum {
  ZX_CHARSET_SINGLE,
  ZX_CHARSET_BIG5,
  ZX_CHARSET_GB18030,
  ZX_CHARSET_SHIFT_JIS,
  ZX_CHARSET_EUC,
  ZX_CHARSET_EUC_JP,
  ZX_CHARSET_EUC_TW
} ZxCharsetForm;

typedef struct {
  const char *name;
  ZxCharsetForm form;
  const char *table, *base;
  const uint32_t *choice; /* Character and preferred pointer pairs, then zero. */
  int size;               /* Pointers in the table of a multibyte set. */
  bool last;              /* Prefer the last pointer of a duplicated character. */
} ZxCharsetTable;

#include "charset_data.h"

typedef struct {
  const ZxCharsetTable *set;
  uint32_t *codes;    /* Character of each pointer. Plane 2 follows the BMP. */
  uint32_t *pointers; /* Pointer plus one of each character, made on first use. */
  unsigned char held[3];
  int count;
} ZxCharset;

enum { ZX_CHARSET_CODES = 0x20000, ZX_CHARSET_OUTPUT = 4 };

static inline int zx_charset_count(void) {
  return (int)(sizeof charset_tables / sizeof charset_tables[0]);
}

static inline const char *zx_charset_name(int index) {
  return charset_tables[index].name;
}

static inline int zx_charset_symbol(char c) {
  return c < '\\' ? c - '#' : c - '#' - 1;
}

/* Tables hold base 91 symbols. The first one of a token selects a step of 1 to
 * 64 from the previous character, an unassigned gap, a rising run, a run shared
 * with the base table, an absolute character or a step of 65 to 792. */
static inline bool zx_charset_unpack(const char *text, const uint32_t *base,
                                     uint32_t *codes, int size) {
  uint32_t previous = 0;
  int at = 0;
  while (*text) {
    int kind = zx_charset_symbol(*text++);
    if (kind < 64) {
      previous += (uint32_t)kind + 1;
    } else if (kind >= 83) {
      previous += (uint32_t)((kind - 83) * 91 + zx_charset_symbol(*text++) + 65);
    } else {
      int value = zx_charset_symbol(text[0]) * 91 + zx_charset_symbol(text[1]);
      text += 2;
      if (kind <= 66) {
        if (value >= size - at) {
          return false;
        }
        for (int i = 0; i <= value; i++, at++) {
          if (kind == 64) {
            codes[at] = 0;
          } else {
            previous = kind == 65 ? previous + 1 : base[at];
            codes[at] = previous;
          }
        }
        continue;
      }
      previous = (uint32_t)((kind - 67) * 8281 + value);
    }
    if (at >= size) {
      return false;
    }
    codes[at++] = previous;
  }
  return at == size;
}

static inline void zx_charset_close(ZxCharset *set) {
  free(set->codes);
  free(set->pointers);
  memset(set, 0, sizeof *set);
}

static inline bool zx_charset_open(ZxCharset *set, const char *name) {
  memset(set, 0, sizeof *set);
  /* The implicit order only changes how the same bytes are displayed. */
  if (!strcmp(name, "ISO-8859-8-I")) {
    name = "ISO-8859-8";
  }
  for (int i = 0; i < zx_charset_count(); i++) {
    if (strcmp(charset_tables[i].name, name)) {
      continue;
    }
    const ZxCharsetTable *table = &charset_tables[i];
    int size = table->form == ZX_CHARSET_SINGLE ? 128 : table->size;
    set->set = table;
    set->codes = malloc((size_t)size * sizeof *set->codes);
    if (!set->codes ||
        (table->base && !zx_charset_unpack(table->base, NULL, set->codes, size)) ||
        !zx_charset_unpack(table->table, set->codes, set->codes, size)) {
      zx_charset_close(set);
      return false;
    }
    return true;
  }
  return false;
}

/* Trail bytes 0x40 to 0x7E come first, then those from HIGH to 0xFE. */
static inline int zx_charset_trail(int byte, int high, int end) {
  if (byte >= 0x40 && byte <= 0x7e) {
    return byte - 0x40;
  }
  return byte >= high && byte <= end ? byte - high + 63 : -1;
}

static const char zx_charset_planes[] = {2, 3, 4, 5, 6, 7, 12, 13, 15};

/* Read a sequence of COUNT bytes. Returns the character, zero for an
 * unassigned one, -1 when it needs more bytes and -2 when it is malformed. */
static inline int zx_charset_read(const ZxCharset *set, const unsigned char *bytes,
                                  int count) {
  int lead = bytes[0], trail = bytes[count - 1], cell = -1, row = lead - 0x81;
  int euc = trail >= 0xa1 && trail <= 0xfe ? trail - 0xa1 : -1;
  switch (set->set->form) {
  case ZX_CHARSET_SINGLE:
    return (int)set->codes[lead - 128];
  case ZX_CHARSET_BIG5:
    cell = zx_charset_trail(trail, 0xa1, 0xfe);
    cell = cell < 0 ? -1 : row * 157 + cell;
    break;
  case ZX_CHARSET_SHIFT_JIS:
    if (lead >= 0xa1 && lead <= 0xdf) {
      return 0xff61 + lead - 0xa1;
    }
    if (lead == 0x80 || lead == 0xa0 || lead > 0xfc) {
      return -2;
    }
    cell = zx_charset_trail(trail, 0x80, 0xfc);
    cell = cell < 0 ? -1 : row * 188 + cell;
    break;
  case ZX_CHARSET_GB18030:
    if (count == 1) {
      if (lead == 0x80) {
        return 0x20ac;
      }
      break;
    }
    if (count > 2 || (trail >= 0x30 && trail <= 0x39)) {
      bool digit = count % 2 == 0;
      if (digit ? trail < 0x30 || trail > 0x39 : trail < 0x81 || trail == 0xff) {
        return -2;
      }
      if (count < 4) {
        return -1;
      }
      int pointer =
          ((row * 10 + bytes[1] - 0x30) * 126 + bytes[2] - 0x81) * 10 + trail - 0x30;
      if (pointer >= 189000) {
        return pointer < 189000 + 0x100000 ? pointer - 189000 + 0x10000 : 0;
      }
      if (pointer >= 39420) {
        return 0;
      }
      size_t i = sizeof charset_gb18030_ranges / sizeof charset_gb18030_ranges[0];
      while (charset_gb18030_ranges[--i][0] > (uint32_t)pointer) {
      }
      uint32_t code = charset_gb18030_ranges[i][1];
      return code ? (int)(code + (uint32_t)pointer - charset_gb18030_ranges[i][0]) : 0;
    }
    cell = zx_charset_trail(trail, 0x80, 0xfe);
    cell = cell < 0 ? -1 : row * 190 + cell;
    break;
  case ZX_CHARSET_EUC_JP:
    if (lead == 0x8e) {
      return count == 1 ? -1 : euc >= 0 && trail <= 0xdf ? 0xff61 + euc : -2;
    }
    if (lead == 0x8f && count < 3) {
      return count == 1 || euc >= 0 ? -1 : -2;
    }
    row = lead == 0x8f ? 94 + bytes[1] - 0xa1 : lead - 0xa1;
    cell = euc < 0 ? -1 : row * 94 + euc;
    break;
  case ZX_CHARSET_EUC_TW: {
    int plane = 0;
    if (lead == 0x8e) {
      if (count == 1) {
        return -1;
      }
      if (count == 2) {
        return trail >= 0xa1 && trail <= 0xb0 ? -1 : -2;
      }
      if (count == 3) {
        return euc >= 0 ? -1 : -2;
      }
      while (plane < (int)sizeof zx_charset_planes &&
             zx_charset_planes[plane] != bytes[1] - 0xa0) {
        plane++;
      }
      if (plane == (int)sizeof zx_charset_planes) {
        return euc < 0 ? -2 : 0;
      }
      plane++;
      lead = bytes[2];
    }
    cell = euc < 0 ? -1 : (plane * 94 + lead - 0xa1) * 94 + euc;
    break;
  }
  case ZX_CHARSET_EUC:
    cell = euc < 0 ? -1 : (lead - 0xa1) * 94 + euc;
    break;
  }
  if (count == 1) {
    /* C1 controls below the lead bytes keep their meaning. */
    if (set->set->form >= ZX_CHARSET_EUC && lead < 0xa1) {
      return lead == 0x8e || lead == 0x8f || lead == 0xa0 ? -2 : lead;
    }
    return lead == 0x80 || lead == 0xff ? -2 : -1;
  }
  if (cell < 0) {
    return -2;
  }
  int code = (int)set->codes[cell];
  return code < 0x10000 ? code : code + 0x10000;
}

/* Feed one byte. Returns the number of characters stored in OUT. */
static inline int zx_charset_decode(ZxCharset *set, int byte,
                                    uint32_t out[ZX_CHARSET_OUTPUT]) {
  if (!set->count && byte < 0x80) {
    out[0] = (uint32_t)byte;
    return 1;
  }
  unsigned char bytes[4];
  int count = set->count;
  memcpy(bytes, set->held, sizeof set->held);
  bytes[count++] = (unsigned char)byte;
  set->count = 0;
  int code = zx_charset_read(set, bytes, count);
  if (code == -1) {
    memcpy(set->held, bytes, (size_t)count);
    set->count = count;
    return 0;
  }
  out[0] = code > 0 ? (uint32_t)code : 0xfffd;
  int written = 1;
  if (code == -2 && (count > 2 || byte < 0x80)) {
    /* Only the lead byte is wrong. Read what followed it on its own. */
    for (int i = 1; i < count; i++) {
      written += zx_charset_decode(set, bytes[i], out + written);
    }
  }
  return written;
}

/* End the input. Returns whether an unfinished character was discarded. */
static inline bool zx_charset_flush(ZxCharset *set) {
  bool unfinished = set->count > 0;
  set->count = 0;
  return unfinished;
}

static inline bool zx_charset_index(ZxCharset *set) {
  if (set->pointers) {
    return true;
  }
  set->pointers = calloc(ZX_CHARSET_CODES, sizeof *set->pointers);
  if (!set->pointers) {
    return false;
  }
  for (int i = 0; i < set->set->size; i++) {
    uint32_t code = set->codes[i];
    if (code && (set->set->last || !set->pointers[code])) {
      set->pointers[code] = (uint32_t)i + 1;
    }
  }
  /* The unused pointer 0xFFFFFFFF wraps to zero, which is unassigned. */
  for (const uint32_t *pair = set->set->choice; pair && *pair; pair += 2) {
    set->pointers[pair[0]] = pair[1] + 1;
  }
  return true;
}

/* Returns the number of bytes, zero for an invisible format character that the
 * set can drop, or -1 when the set cannot represent CODE. */
static inline int zx_charset_encode(ZxCharset *set, uint32_t code,
                                    unsigned char out[ZX_CHARSET_OUTPUT]) {
  if (code < 0x80) {
    out[0] = (unsigned char)code;
    return 1;
  }
  ZxCharsetForm form = set->set->form;
  if (form == ZX_CHARSET_SINGLE) {
    /* The later byte is the standard one where IBM874 repeats a mark. */
    for (int i = 127; i >= 0; i--) {
      if (set->codes[i] == code) {
        out[0] = (unsigned char)(i + 128);
        return 1;
      }
    }
  } else {
    uint32_t index = code < 0x10000                      ? code
                     : code >= 0x20000 && code < 0x30000 ? code - 0x10000
                                                         : 0;
    if (!zx_charset_index(set)) {
      return -1;
    }
    int pointer = (int)set->pointers[index] - 1;
    if (pointer >= 0) {
      int count = 0;
      if (form >= ZX_CHARSET_EUC) {
        int plane = pointer / 8836;
        if (plane && form == ZX_CHARSET_EUC_TW) {
          out[count++] = 0x8e;
          out[count++] = (unsigned char)(0xa0 + zx_charset_planes[plane - 1]);
        } else if (plane) {
          out[count++] = 0x8f;
        }
        out[count++] = (unsigned char)(0xa1 + pointer % 8836 / 94);
        out[count++] = (unsigned char)(0xa1 + pointer % 94);
        return count;
      }
      int width = form == ZX_CHARSET_BIG5      ? 157
                  : form == ZX_CHARSET_GB18030 ? 190
                                               : 188;
      int trail = pointer % width;
      int high = form == ZX_CHARSET_BIG5 ? 0xa1 : 0x80;
      out[count++] = (unsigned char)(0x81 + pointer / width);
      out[count++] = (unsigned char)(trail < 63 ? 0x40 + trail : high + trail - 63);
      return count;
    }
    if (code >= 0xff61 && code <= 0xff9f &&
        (form == ZX_CHARSET_SHIFT_JIS || form == ZX_CHARSET_EUC_JP)) {
      out[0] = 0x8e;
      int count = form == ZX_CHARSET_EUC_JP;
      out[count++] = (unsigned char)(0xa1 + code - 0xff61);
      return count;
    }
    if (form == ZX_CHARSET_GB18030 && code <= 0x10ffff &&
        !(code >= 0xd800 && code <= 0xdfff)) {
      uint32_t value = 0;
      size_t ranges = sizeof charset_gb18030_ranges / sizeof charset_gb18030_ranges[0];
      if (code >= 0x10000) {
        value = code - 0x10000 + 189000;
      }
      for (size_t i = 0; i < ranges && !value; i++) {
        const uint32_t *range = charset_gb18030_ranges[i];
        uint32_t end = i + 1 < ranges ? charset_gb18030_ranges[i + 1][0] : 39420;
        if (range[1] && code >= range[1] && code - range[1] < end - range[0]) {
          value = range[0] + code - range[1];
          break;
        }
      }
      if (value || code == charset_gb18030_ranges[0][1]) {
        out[3] = (unsigned char)(0x30 + value % 10);
        out[2] = (unsigned char)(0x81 + value / 10 % 126);
        out[1] = (unsigned char)(0x30 + value / 1260 % 10);
        out[0] = (unsigned char)(0x81 + value / 12600);
        return 4;
      }
    }
    if (code < 0xa0 &&
        zx_charset_read(set, (unsigned char[]){(unsigned char)code}, 1) == (int)code) {
      out[0] = (unsigned char)code;
      return 1;
    }
  }
  for (size_t i = 0; i < sizeof charset_ignored / sizeof charset_ignored[0]; i++) {
    if (code >= charset_ignored[i][0] && code <= charset_ignored[i][1]) {
      return 0;
    }
  }
  return -1;
}

#endif
