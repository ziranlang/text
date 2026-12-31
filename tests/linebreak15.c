#include "../linebreak15.h"
#include <assert.h>

int main(void) {
  uint8_t state = 0;
  assert(zx_text_line15(&state, '$') == ZX_LB15_NONE);
  assert(zx_text_line15(&state, '(') == ZX_LB15_NONE);
  assert(zx_text_line15(&state, '\r') == ZX_LB15_NONE);
  assert(zx_text_line15(&state, '\n') == ZX_LB15_NONE);
  assert(zx_text_line15(&state, 0x1f1e6) == ZX_LB15_MANDATORY);
  assert(zx_text_line15(&state, 0x1f1e7) == ZX_LB15_NONE);
  assert(zx_text_line15(&state, 0x1f1e8) == ZX_LB15_ALLOWED);
  assert(zx_text_line15(&state, 0x200d) == ZX_LB15_NONE);
  assert(zx_text_line15(&state, 0x1f431) == ZX_LB15_NONE);
  for (uint32_t c = 0; c <= 0x10ffff; c++) {
    assert(zx_lb15_property(c) < 43);
    assert(zx_text_line15(&state, c) <= ZX_LB15_MANDATORY);
  }
  return 0;
}
