#include "../web_multibyte.h"
#include <assert.h>
#include <stdio.h>

static ZxCharset set;
static unsigned sum, count;

static void check(const unsigned char *input, size_t length) {
  unsigned char out[12];
  size_t written;
  if (zx_web_multi_utf8(&set, input, length, out, sizeof out, &written)) {
    count++;
    for (size_t i = 0; i < written; i++) {
      sum = sum * 31 + out[i];
    }
    sum = sum * 31 + 256;
  } else {
    sum = sum * 31 + 257;
  }
}

int main(void) {
  const char *names[] = {"Shift_JIS", "EUC-JP", "GBK", "Big5", "EUC-KR"};
  for (int i = 0; i < 5; i++) {
    assert(zx_web_multi_open(&set, names[i]));
    for (int j = 0; j < 65536; j++) {
      unsigned char pair[] = {(unsigned char)(j >> 8), (unsigned char)j};
      check(pair, 2);
    }
    if (i == 1) {
      for (int j = 0; j < 94 * 94; j++) {
        unsigned char triple[] = {0x8f, (unsigned char)(0xa1 + j / 94),
                                  (unsigned char)(0xa1 + j % 94)};
        check(triple, 3);
      }
    }
    zx_charset_close(&set);
  }
  assert(zx_web_multi_open(&set, "gb18030"));
  size_t written;
  unsigned char out[4];
  const unsigned char bytes[] = {0x94, 0x39, 0xda, 0x33};
  assert(!zx_web_multi_utf8(&set, bytes, 3, out, 4, &written) && !written);
  assert(!zx_web_multi_utf8(&set, bytes, 4, out, 3, &written) && !written);
  assert(zx_web_multi_utf8(&set, bytes, 4, out, 4, &written) && written == 4);
  assert(!memcmp(out, "\xf0\x9f\x92\xa9", 4));
  zx_charset_close(&set);
  assert(zx_web_multi_open(&set, "Big5"));
  const unsigned char pair[] = {0x88, 0x62};
  assert(!zx_web_multi_utf8(&set, pair, 2, out, 3, &written) && !written);
  assert(zx_web_multi_utf8(&set, pair, 2, out, 4, &written) && written == 4);
  assert(!memcmp(out, "\xc3\x8a\xcc\x84", 4));
  zx_charset_close(&set);
  assert(count == 185309 && sum == 0x2ccd4e9eu);
  printf("%u decoded, checksum %08x\n", count, sum);
  return 0;
}
