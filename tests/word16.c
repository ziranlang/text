#include "../word16.h"
#include <assert.h>
#include <string.h>

static void check(const char *text, size_t first, size_t last) {
  const unsigned char *s = (const unsigned char *)text;
  size_t n = strlen(text);
  assert(zx_text_word16(s, n, 0) == first);
  assert(zx_text_word16(s, n, 1) == last);
}

int main(void) {
  check("", 0, 0);
  check("a_b 3.14", 3, 4);
  check("can't", 5, 0);
  check("🇵🇾🇧", 8, 8);
  check("א\"ב", 5, 0);
  check("a\xcc\x81.", 3, 3);
  check("\r\n", 2, 0);
  check("\u200d\u0308⌚", 5, 5);
}
