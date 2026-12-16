#ifndef ZIRAN_TEXT_ROPE_H
#define ZIRAN_TEXT_ROPE_H

#include <ziran_value.h>

/* Building output strings appends through a binary counter so repeated
   concatenation stays balanced on runners that store flat strings. */
#define ZX_ROPE_LEVELS 32

typedef struct {
  zx_value value;
  int set;
} ZxRopeLevel;

typedef struct {
  ZxRopeLevel levels[ZX_ROPE_LEVELS];
  int used;
} ZxRope;

static inline void zx_rope_init(ZxRope *rope) {
  for (int level = 0; level < ZX_ROPE_LEVELS; level++) {
    rope->levels[level].value = __zxv_empty_string();
    rope->levels[level].set = 0;
  }
  rope->used = 0;
}

static inline void zx_rope_append(ZxRope *rope, zx_value piece) {
  int level = 0;
  while (level < ZX_ROPE_LEVELS && rope->levels[level].set) {
    piece = zxv_concat(rope->levels[level].value, piece);
    rope->levels[level].value = __zxv_empty_string();
    rope->levels[level].set = 0;
    level++;
  }
  if (level == ZX_ROPE_LEVELS) {
    level = ZX_ROPE_LEVELS - 1;
    piece = zxv_concat(rope->levels[level].value, piece);
    rope->levels[level].value = __zxv_empty_string();
    rope->levels[level].set = 0;
  }
  rope->levels[level].value = piece;
  rope->levels[level].set = 1;
  if (level + 1 > rope->used) {
    rope->used = level + 1;
  }
}

static inline zx_value zx_rope_build(ZxRope *rope) {
  zx_value result = __zxv_empty_string();
  for (int level = rope->used - 1; level >= 0; level--) {
    if (rope->levels[level].set) {
      result = zxv_concat(result, rope->levels[level].value);
      rope->levels[level].value = __zxv_empty_string();
      rope->levels[level].set = 0;
    }
  }
  rope->used = 0;
  return result;
}

#endif
