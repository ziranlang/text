#include <stdio.h>
#include <unicode/uchar.h>
#include <unicode/utf8.h>

static void scan(const uint8_t *s, int32_t n) {
  for (int32_t i = 0; i < n;) {
    int32_t c;
    U8_NEXT(s, i, n, c);
    printf("%d@%d ", c, i);
  }
  puts("");
}

int main(void) {
  /* Exercise every lead/second combination, including all restricted
   * ranges. Compare a digest per lead to keep the output small. */
  for (int lead = 0; lead < 256; ++lead) {
    uint32_t digest = 0;
    for (int second = 0; second < 256; ++second) {
      uint8_t pair[4] = {lead, second, 128, 128};
      int32_t i = 0, value;
      U8_NEXT(pair, i, 4, value);
      digest = digest * 31u + (uint32_t)value * 5u + i;
      if (value >= 0) {
        int32_t j = 0, fast;
        U8_NEXT_UNSAFE(pair, j, fast);
        if (j != i || fast != value) return 1;
      }
    }
    printf("%u\n", digest);
  }
  const uint8_t bytes[] = {0, 127, 128, 191, 192, 175, 193, 194, 128, 223, 191,
    224, 159, 128, 224, 160, 128, 237, 159, 191, 237, 160, 128, 239, 191, 191,
    240, 143, 191, 191, 240, 144, 128, 128, 244, 143, 191, 191, 244, 144, 128,
    128, 245, 255, 226, 130, 65, 240, 159, 152, 66, 240, 159, 152, 128, 0};
  scan(bytes, sizeof(bytes));
  for (int n = 1; n <= 4; ++n) scan(bytes + sizeof(bytes) - 5, n);
  int32_t pos = 0, c;
  U8_NEXT("\xe2\x82", pos, -1, c);
  printf("%d@%d\n", c, pos);
  const int32_t points[] = {-1, 0, 9, 13, 28, 32, 65, 73, 133, 160, 181, 223,
    304, 305, 383, 0x345, 0x3a3, 0x3c2, 0x13a0, 0x1680, 0x180e, 0x1e9e,
    0x1f88, 0x2000, 0x2007, 0x200a, 0x200b, 0x2028, 0x2029, 0x202f, 0x205f,
    0x212a, 0x3000, 0xab70, 0xd800, 0xfb00, 0xfeff, 0x10400, 0x10ffff, 0x110000};
  for (size_t i = 0; i < sizeof(points) / sizeof(points[0]); ++i) {
    c = points[i];
    printf("%d %d %d %d\n", c, u_foldCase(c, U_FOLD_CASE_DEFAULT),
           u_foldCase(c, U_FOLD_CASE_EXCLUDE_SPECIAL_I), u_isUWhiteSpace(c));
  }
  return 0;
}
