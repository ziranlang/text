#include "../grapheme16-utf8.h"
#include <assert.h>
#include <string.h>

static void check(const char *text, int extended, const size_t *offsets, size_t count) {
  const unsigned char *s = (const unsigned char *)text;
  size_t n = strlen(text), at = 0, index = 0;
  uint16_t state = 0;
  while (at < n) {
    size_t before = at;
    unsigned c;
    assert(zx_text_utf8_next(s, n, &at, &c) == ZX_TEXT_OK);
    int edge = before == offsets[index];
    assert(zx_text_grapheme16(&state, c, extended) == edge);
    assert(zx_text_grapheme16_boundary(s, n, before, extended) == edge);
    assert(zx_text_grapheme16_prev(s, n, before, extended) ==
           offsets[index ? index - 1 : 0]);
    index += edge;
    assert(index < count &&
           zx_text_grapheme16_next(s, n, before, extended) == offsets[index]);
  }
  assert(index + 1 == count && offsets[index] == n);
  assert(zx_text_grapheme16_prev(s, n, n, extended) == offsets[index ? index - 1 : 0]);
}

int main(void) {
  check("", 1, (size_t[]){0}, 1);
  check("a\r\né", 1, (size_t[]){0, 1, 3, 6}, 4);
  check("👩🏽‍💻क्ष🇵🇾🇦", 1, (size_t[]){0, 15, 24, 32, 36}, 5);
  check("क्ष", 0, (size_t[]){0, 6, 9}, 3);
  check("각", 1, (size_t[]){0, 9}, 2);
  return 0;
}
