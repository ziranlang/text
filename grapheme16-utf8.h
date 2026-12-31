#ifndef ZIRAN_TEXT_GRAPHEME16_UTF8_H
#define ZIRAN_TEXT_GRAPHEME16_UTF8_H
#include "grapheme16.h"
#include "ziran_text.h"

/* All cursor routines take well-formed UTF-8 and scalar-aligned offsets. */
static inline unsigned zx_g16_prev_prop(const unsigned char *s, size_t *at) {
  size_t end = *at;
  while (*at && (s[--*at] & 0xc0) == 0x80) {
  }
  unsigned c = 0;
  size_t start = *at;
  if (start < end) {
    zx_text_utf8_next(s, end, &start, &c);
  }
  return zx_g16_property(c);
}

/* A random access query needs lookbehind only for GB9c, GB11 and GB12/13. */
static inline int zx_text_grapheme16_boundary(const unsigned char *s, size_t n,
                                              size_t at, int extended) {
  if (!at || at >= n) {
    return at <= n;
  }
  unsigned c;
  size_t i = at;
  if (zx_text_utf8_next(s, n, &i, &c) != ZX_TEXT_OK) {
    return 0;
  }
  unsigned b = zx_g16_property(c) & 15, p = zx_g16_prev_prop(s, &at), a = p & 15;
  unsigned state = a + 1;
  if (b == ZX_G16_Regional_Indicator && a == ZX_G16_Regional_Indicator) {
    state |= ZX_G16_ODD;
    while (at && (zx_g16_prev_prop(s, &at) & 15) == ZX_G16_Regional_Indicator) {
      state ^= ZX_G16_ODD;
    }
  } else if (b == ZX_G16_Extended_Pictographic && a == ZX_G16_ZWJ) {
    while (at) {
      unsigned prior = zx_g16_prev_prop(s, &at) & 15;
      if (prior == ZX_G16_Extend) {
        continue;
      }
      if (prior == ZX_G16_Extended_Pictographic) {
        state |= ZX_G16_JOIN;
      }
      break;
    }
  } else if (extended && b == ZX_G16_InCB_Consonant) {
    unsigned link = 0;
    while (p & 48) {
      link |= p & 32;
      if (!at) {
        break;
      }
      p = zx_g16_prev_prop(s, &at);
    }
    if (link && (p & 15) == ZX_G16_InCB_Consonant) {
      state |= ZX_G16_LINK;
    }
  }
  return zx_g16_break(state, b, extended);
}

/* Strict predecessor/successor, clamped to the start/end of the input.
 * A forward scan from a known cluster boundary needs no preceding context. */
static inline size_t zx_text_grapheme16_prev(const unsigned char *s, size_t n,
                                             size_t at, int extended) {
  if (at > n) {
    return n;
  }
  while (at) {
    do {
      --at;
    } while (at && (s[at] & 0xc0) == 0x80);
    if (zx_text_grapheme16_boundary(s, n, at, extended)) {
      break;
    }
  }
  return at;
}

static inline size_t zx_text_grapheme16_next(const unsigned char *s, size_t n,
                                             size_t at, int extended) {
  if (at >= n) {
    return n;
  }
  if (!zx_text_grapheme16_boundary(s, n, at, extended)) {
    at = zx_text_grapheme16_prev(s, n, at, extended);
  }
  uint16_t state = 0;
  size_t start = at;
  while (at < n) {
    size_t before = at;
    unsigned c;
    if (zx_text_utf8_next(s, n, &at, &c) != ZX_TEXT_OK) {
      return n;
    }
    if (zx_text_grapheme16(&state, c, extended) && before != start) {
      return before;
    }
  }
  return n;
}
#endif
