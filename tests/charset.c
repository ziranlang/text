/* Character set streams. Builds as a program of Ziran and as an ordinary native
 * one. charset.py compares every sequence with ICU and iconv. */
#include "../charset.h"
#include <assert.h>
#include <stdio.h>

static ZxCharset stream;

int charset_select(const char *name) {
  zx_charset_close(&stream);
  return zx_charset_open(&stream, name);
}

/* Decode a separate input. The first result counts characters. */
void charset_decode(const unsigned char *bytes, int count, uint32_t *out) {
  uint32_t *at = out + 1;
  for (int i = 0; i < count; i++) {
    at += zx_charset_decode(&stream, bytes[i], at);
  }
  if (zx_charset_flush(&stream)) {
    *at++ = 0xfffd;
  }
  out[0] = (uint32_t)(at - out - 1);
}

int charset_encode(uint32_t code, unsigned char *out) {
  return zx_charset_encode(&stream, code, out);
}

static void check(const char *name, const char *bytes, int count, const uint32_t *codes,
                  uint32_t length) {
  uint32_t out[33];
  assert(charset_select(name));
  charset_decode((const unsigned char *)bytes, count, out);
  assert(out[0] == length && !memcmp(out + 1, codes, length * sizeof *codes));
}

int main(void) {
  check("KOI8-R", "\xf0\xd2", 2, (uint32_t[]){0x41f, 0x440}, 2);
  check("SHIFT_JIS", "\x95\x5c\\\xb1", 4, (uint32_t[]){0x8868, 0x5c, 0xff71}, 3);
  check("BIG5-HKSCS", "\x87\x40\xa4\x40", 4, (uint32_t[]){0x43f0, 0x4e00}, 2);
  check("GB18030", "\x94\x39\xda\x33", 4, (uint32_t[]){0x1f4a9}, 1);
  check("EUC-TW", "\x8e\xa3\xa1\xa1\xc4\xa1", 6, (uint32_t[]){0x4e28, 0x4e00}, 2);
  /* A control inside an unfinished character always reaches the reader. */
  check("SHIFT_JIS", "\x82\033[m\x82", 5, (uint32_t[]){0xfffd, 033, '[', 'm', 0xfffd},
        5);
  check("GB18030", "\x81\x30\x81\033", 4, (uint32_t[]){0xfffd, '0', 0xfffd, 033}, 4);
  check("EUC-JP", "\x8f\xb0\n\xff", 4, (uint32_t[]){0xfffd, 0xfffd, '\n', 0xfffd}, 4);
  check("ISO-8859-1", "\x9b\xff", 2, (uint32_t[]){0x9b, 0xff}, 2);

  /* Everything that a set encodes reads back as the same character. */
  uint32_t total = 0, sum = 0;
  for (int i = 0; i < zx_charset_count(); i++) {
    assert(charset_select(zx_charset_name(i)));
    for (uint32_t code = 0; code < 0x30000; code += code < 0x1100 ? 1 : 7) {
      unsigned char bytes[ZX_CHARSET_OUTPUT];
      uint32_t out[8];
      int count = charset_encode(code, bytes);
      if (count > 0) {
        charset_decode(bytes, count, out);
        assert(out[0] == 1 && out[1] == code);
        total++;
      }
      for (int n = 0; n < count; n++) {
        sum = sum * 31 + bytes[n];
      }
    }
  }
  assert(!charset_select("ISO-2022-JP") && charset_select("ISO-8859-8-I"));
  zx_charset_close(&stream);
  printf("%d character sets, %u round trips, checksum %08x\n", zx_charset_count(),
         total, sum);
  return 0;
}
