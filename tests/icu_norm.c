#include <stdio.h>
#include <unicode/uchar.h>
#include <unicode/unorm2.h>
#include "../../../../../harmony/harmony/xcode/codex-rs/file-search/src/matcher.c"

static void mapping(UChar32 c, int cap, UErrorCode err) {
  const UNormalizer2 *nfkd = unorm2_getNFKDInstance(&err);
  if (!nfkd) {
    printf("failed %d\n", err);
    return;
  }
  UChar buf[40] = {123, 456};
  int n = unorm2_getDecomposition(nfkd, c, cap ? buf : NULL, cap, &err);
  printf("%d %d", n, err);
  for (int i = 0; i < cap && i <= n + 2; ++i) {
    printf(" %d", buf[i]);
  }
  puts("");
}

int main(void) {
  UErrorCode status = U_ZERO_ERROR;
  const UNormalizer2 *nfkd = unorm2_getNFKDInstance(&status);
  status = U_ILLEGAL_ARGUMENT_ERROR;
  int result = unorm2_getDecomposition(nfkd, 0xe9, NULL, 0, &status);
  printf("%d %d\n", result, status);
  status = U_ZERO_ERROR;
  result = unorm2_getDecomposition(nfkd, 0xe9, NULL, 1, &status);
  printf("%d %d\n", result, status);
  UChar32 cases[] = {-1,      0x110000, 0xd800,  'a',    'B',    '5',    0xe9,
                     0x1fa,   0x1e69,   0x345,   0x2165, 0xb2,   0x661,  0x4e00,
                     0x1d15e, 0x10400,  0x1f431, 0xac01, 0xfb03, 0xfdfa, 0x1d400};
  for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
    UChar32 c = cases[i];
    printf("%d %d %d %d %d %d %d\n", c, u_isULowercase(c), u_isUUppercase(c),
           u_isUAlphabetic(c), u_isalnum(c), (int)U_GET_GC_MASK(c),
           (int)(U_GET_GC_MASK(c) & U_GC_N_MASK));
    mapping(c, 40, U_ZERO_ERROR);
  }
  for (int i = -1; i <= 3; ++i) {
    mapping(0xe9, i, U_ZERO_ERROR);
  }
  mapping(0xe9, 3, U_STRING_NOT_TERMINATED_WARNING);
  mapping(0xe9, 3, U_ILLEGAL_ARGUMENT_ERROR);
  const char *path = "👩🏽‍💻/Café/é🇵🇾";
  size_t n = 0, offsets[64], count = 0;
  uint32_t indices[64];
  if (!xcode_search_offsets(path, strlen(path), &n, offsets)) {
    return 1;
  }
  for (size_t i = 0; i <= n; ++i) {
    printf("%d ", (int)offsets[i]);
  }
  struct pattern *pattern = xcode_pattern_new("cafe", 4);
  if (!pattern) {
    return 2;
  }
  int64_t score = xcode_pattern_score(pattern, path, strlen(path), &n, indices, &count);
  printf("%d %d %d\n", (int)score, (int)n, (int)count);
  xcode_pattern_free(pattern);
  return score < 0 || xcode_search_offsets("a\xf0\x9f", 3, &n, offsets);
}
