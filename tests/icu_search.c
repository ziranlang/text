#include <stdio.h>
#include "../../../../../harmony/harmony/xcode/codex-rs/rollout/src/search.c"

int main(void) {
  struct xc_search *q = NULL;
  const uint8_t term[] = "kσß";
  uint8_t line[80] = "　A   Kςẞ\tB　";
  int error = xc_search_new(term, sizeof(term)-1, &q);
  if (error) return error;
  size_t n = strlen((char *)line);
  printf("%d\n", xc_search_record(q, line, n));
  n = xc_search_excerpt(q, line, n, sizeof(line));
  line[n] = 0;
  printf("%s\n", line);
  uint8_t broken[40] = "\xf0\x9f" "kσß";
  printf("%d %zu\n", xc_search_record(q, broken, 7),
         xc_search_excerpt(q, broken, 7, sizeof(broken)));
  uint8_t long_line[400];
  for (size_t i = 0; i < 180; ++i) {
    long_line[2*i] = 0xc3;
    long_line[2*i+1] = 0xa9;
  }
  memcpy(long_line + 120, term, sizeof(term)-1);
  long_line[125] = ' ';
  n = xc_search_excerpt(q, long_line, 360, sizeof(long_line));
  long_line[n] = 0;
  printf("%zu %s\n", n, long_line);
  xc_search_free(q);
  printf("%d\n", xc_search_new(broken, 2, &q));
  return 0;
}
