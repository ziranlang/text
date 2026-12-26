#include "../standards.h"
#include "../paragraph.h"
#include <assert.h>

int main(void) {
  uint32_t in[] = {0x41, 0x30a, 0, 0xdf}, out[72];
  unsigned char boundaries[5];
  assert(zx_unicode_transform(in, 4, U_NFC, out) == 3 && out[0] == 0xc5 && !out[1]);
  assert(zx_unicode_transform(in + 3, 1, U_FOLD, out) == 2 && out[0] == 's' &&
         out[1] == 's');
  assert(zx_unicode_breaks(in, 4, U_GRAPHEME, boundaries) && !boundaries[1] &&
         boundaries[2] && boundaries[4]);
  BidiCharacter chars[3];
  size_t order[3], used;
  assert(zx_unicode_paragraph((uint32_t[]){0x5d0, 0x5d1, 65}, 3, -1, chars, order,
                              &used) == 1 &&
         used == 3 && order[0] == 2 && order[1] == 1);
  return 0;
}
