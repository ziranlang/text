#ifndef ZX_TEXT_STANDARDS_H
#define ZX_TEXT_STANDARDS_H
#include <stdint.h>
#include <stdlib.h>
#include "standards_data.h"
#define U_COUNT(t) (sizeof(t) / sizeof((t)[0]))

static inline unsigned u_prop(const uint32_t *t, size_t n, uint32_t c) {
  size_t a = 0, b = n / 2;
  while (a + 1 < b) {
    size_t m = (a + b) / 2;
    if (t[2 * m] <= c) {
      a = m;
    } else {
      b = m;
    }
  }
  return t[2 * a + 1];
}

#define PROP(t, c) u_prop(u_##t, U_COUNT(u_##t), c)

static inline const uint32_t *u_map(const uint32_t *t, size_t n, int stride,
                                    uint32_t c) {
  size_t a = 0, b = n / stride;
  while (a < b) {
    size_t m = (a + b) / 2;
    const uint32_t *r = t + m * stride;
    if (*r == c) {
      return r;
    }
    if (*r < c) {
      a = m + 1;
    } else {
      b = m;
    }
  }
  return NULL;
}

#define MAP(t, s, c) u_map(u_##t, U_COUNT(u_##t), s, c)

enum { U_NFD, U_NFC, U_NFKD, U_NFKC, U_FOLD, U_SIMPLE, U_TURKIC };

static inline size_t u_expand(uint32_t c, int compat, uint32_t *out) {
  if (c >= 0xac00 && c <= 0xd7a3) {
    unsigned v = c - 0xac00;
    out[0] = 0x1100 + v / 588;
    out[1] = 0x1161 + v / 28 % 21;
    if (v % 28) {
      out[2] = 0x11a7 + v % 28;
      return 3;
    }
    return 2;
  }
  const uint32_t *r = MAP(dec, 4, c);
  if (!r || (!compat && r[3])) {
    *out = c;
    return 1;
  }
  size_t n = 0;
  for (unsigned i = 0; i < r[2]; i++) {
    n += u_expand(u_seq[r[1] + i], compat, out + n);
  }
  return n;
}

static inline uint32_t u_join(uint32_t x, uint32_t y) {
  if (x >= 0x1100 && x <= 0x1112 && y >= 0x1161 && y <= 0x1175) {
    return 0xac00 + ((x - 0x1100) * 21 + y - 0x1161) * 28;
  }
  if (x >= 0xac00 && x <= 0xd7a3 && (x - 0xac00) % 28 == 0 && y > 0x11a7 &&
      y <= 0x11c2) {
    return x + y - 0x11a7;
  }
  size_t a = 0, b = U_COUNT(u_comp) / 3;
  while (a < b) {
    size_t m = (a + b) / 2;
    const uint32_t *r = u_comp + 3 * m;
    if (r[0] == x && r[1] == y) {
      return r[2];
    }
    if (r[0] < x || (r[0] == x && r[1] < y)) {
      a = m + 1;
    } else {
      b = m;
    }
  }
  return 0;
}

/* Caller provides 18 scalars per input scalar (Unicode 17 maximum recursive expansion).
 */
static inline size_t zx_unicode_transform(const uint32_t *s, size_t n, int mode,
                                          uint32_t *out) {
  size_t k = 0;
  for (size_t i = 0; i < n; i++) {
    if (mode >= U_FOLD) {
      const uint32_t *r = mode == U_TURKIC ? MAP(turkic, 3, s[i]) : NULL;
      if (!r) {
        r = mode == U_SIMPLE ? MAP(simple, 3, s[i]) : MAP(fold, 3, s[i]);
      }
      if (!r) {
        out[k++] = s[i];
      } else {
        for (unsigned j = 0; j < r[2]; j++) {
          out[k++] = u_seq[r[1] + j];
        }
      }
      continue;
    }
    size_t end = k + u_expand(s[i], mode >= U_NFKD, out + k);
    for (; k < end; k++) {
      uint32_t c = out[k];
      unsigned cl = PROP(ccc, c);
      size_t j = k;
      while (cl && j && PROP(ccc, out[j - 1]) > cl) {
        out[j] = out[j - 1];
        j--;
      }
      out[j] = c;
    }
  }
  if (mode != U_NFC && mode != U_NFKC) {
    return k;
  }
  size_t start = 0, used = 0;
  unsigned last = 0;
  for (size_t i = 0; i < k; i++) {
    unsigned cl = PROP(ccc, out[i]);
    uint32_t merged = used && (!last || last < cl) ? u_join(out[start], out[i]) : 0;
    if (merged) {
      out[start] = merged;
    } else {
      if (!cl) {
        start = used;
      }
      out[used++] = out[i];
      last = cl;
    }
  }
  return used;
}

#include "boundaries.h"
#undef PROP
#undef MAP
#undef U_COUNT
#endif
