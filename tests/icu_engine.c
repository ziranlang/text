#include <stdio.h>
#include <stdbool.h>
#include <unicode/utf8.h>
#include "validator.h"

int main(void) {
  const unsigned char path[] = "dir/α/𐐀";
  printf("%d %d %d\n", utf8(path, sizeof(path) - 1), utf8(path, sizeof(path) - 2),
         utf8(path, (size_t)INT32_MAX + 1));
  return 0;
}
