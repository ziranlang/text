#include "../unicode_input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  const unsigned char marked[] = {0xef, 0xbb, 0xbf, 0, 0xed, 0xa0, 0x80};
  assert(zx_unicode_input(NULL, 0) == ZX_INPUT_UTF8);
  assert(zx_unicode_input(marked, 2) == ZX_INPUT_UNKNOWN);
  assert(zx_unicode_input(marked, 4) == ZX_INPUT_UTF8);
  assert(zx_unicode_input(marked, 7) == ZX_INPUT_UTF8_INVALID);
  assert(zx_unicode_input(marked + 4, 3) == ZX_INPUT_UNKNOWN);
  const unsigned char bytes[][9] = {{0, 0xff, 0xfe, 65, 0, 0x3e, 0xd8, 0x80, 0xdd},
                                    {0, 0xfe, 0xff, 0, 65, 0xd8, 0x3e, 0xdd, 0x80}};
  for (int i = 0; i < 2; i++) {
    const unsigned char *src = bytes[i] + 1;
    ZxUnicodeInput order = zx_unicode_input(src, 8);
    assert(order == (i ? ZX_INPUT_UTF16_BE : ZX_INPUT_UTF16_LE));
    char out[5];
    ZxTextResult r = zx_input_utf16(src + 2, 6, order, NULL, 0);
    assert(r.status == ZX_TEXT_OK && r.read == 6 && r.written == 5);
    r = zx_input_utf16(src + 2, 6, order, out, 4);
    assert(r.status == ZX_TEXT_FULL && r.read == 2 && r.written == 1);
    r = zx_input_utf16(src + 2, 6, order, out, 5);
    assert(r.status == ZX_TEXT_OK && !memcmp(out, "A\xf0\x9f\xa6\x80", 5));
    for (size_t length = 3; length <= 5; length++) {
      r = zx_input_utf16(src + 2, length, order, out, 5);
      assert(r.status == ZX_TEXT_SPLIT && r.read == 2 && r.written == 1);
    }
    r = zx_input_utf16(src + 6, 2, order, out, 5);
    assert(r.status == ZX_TEXT_INVALID && !r.read && !r.written);
  }
  puts("Unicode byte streams passed");
  return 0;
}
