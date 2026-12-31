#include "../web_single.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
  uint32_t high[128];
  unsigned char out[3];
  size_t written;
  assert(!zx_web_single_open("UTF-8", high));
  assert(zx_web_single_open("IBM866", high));
  assert(
      zx_web_single_utf8(high, (const unsigned char *)"\0\xaf", 2, out, 3, &written));
  assert(written == 3 && !memcmp(out, "\0\xd0\xbf", 3));
  assert(zx_web_single_open("KOI8-U", high));
  assert(high[46] == 0x45e && high[62] == 0x40e);
  assert(zx_web_single_open("windows-1255", high) && high[74] == 0x5ba);
  assert(zx_web_single_open("windows-874", high) && !high[91]);
  assert(zx_web_single_open("windows-1253", high));
  assert(
      !zx_web_single_utf8(high, (const unsigned char *)"a\xaa", 2, out, 3, &written));
  assert(written == 1 && out[0] == 'a');
  unsigned count = 0, sum = 0;
  for (size_t i = 0; i < sizeof zx_web_single_indexes / sizeof *zx_web_single_indexes;
       i++) {
    assert(zx_web_single_open(zx_web_single_indexes[i].name, high));
    for (int b = 0; b < 256; b++) {
      unsigned char byte = (unsigned char)b;
      if (zx_web_single_utf8(high, &byte, 1, out, 3, &written)) {
        count++;
        for (size_t j = 0; j < written; j++) {
          sum = 31 * sum + out[j];
        }
        assert(!zx_web_single_utf8(high, &byte, 1, out, written - 1, &written));
      }
      assert(!written);
    }
  }
  assert(count == 7018 && sum == 0xe456ebf1u);
  printf("%u mapped bytes, checksum %08x\n", count, sum);
  return 0;
}
