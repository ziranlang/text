#include "../overwrite.h"
#include <assert.h>

int main(void) {
  ZxOverwrite log = {0};
  ZxOverwriteStep step;
  assert(!zx_overwrite_pop(&log, 0, &step));
  assert(zx_overwrite_push(&log, 0, 0, 1, "界", 3));
  assert(!zx_overwrite_absorb(&log, 2));
  assert(zx_overwrite_absorb(&log, 1));
  const unsigned char *old = zx_overwrite_pop(&log, 0, &step);
  assert(old && step.original == 3 && !memcmp(old, "界", 3));
  for (size_t i = 0; i < 4096; ++i)
    assert(zx_overwrite_push(&log, i, i, 1, "x\0y", 3));
  assert(zx_overwrite_contiguous(&log, 4096, 17));
  assert(!zx_overwrite_contiguous(&log, 4095, 17));
  assert(!zx_overwrite_push(&log, 0, SIZE_MAX, 1, NULL, 0));
  assert(!zx_overwrite_push(&log, 0, 0, 1, NULL, SIZE_MAX));
  assert(zx_overwrite_push(&log, 4096, 4100, 1, NULL, 0));
  assert(!zx_overwrite_contiguous(&log, 4101, 4100));
  assert(zx_overwrite_pop(&log, 4101, &step) && step.before == 4096);
  for (size_t i = 4096; i; --i) {
    old = zx_overwrite_pop(&log, i, &step);
    assert(old && step.start == i - 1 && !memcmp(old, "x\0y", 3));
  }
  assert(zx_overwrite_push(&log, 0, 0, 1, NULL, 0));
  assert(!zx_overwrite_pop(&log, 2, &step) && !log.used);
  zx_overwrite_free(&log);
}
