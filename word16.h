#ifndef ZIRAN_TEXT_WORD16_H
#define ZIRAN_TEXT_WORD16_H
#include "word16-data.h"
#include "ziran_text.h"

/* Unicode 16 word boundaries. The same scanner operates on scalar positions
 * for ZX and byte offsets for native editors. The latter require valid UTF-8. */
static inline unsigned zx_w16_read(const unsigned char *bytes, const uint32_t *points,
                                   size_t n, size_t *at, int reverse) {
  unsigned c = 0;
  if (points) {
    c = reverse ? points[--*at] : points[(*at)++];
  } else if (reverse) {
    size_t end = *at;
    while (*at && (bytes[--*at] & 0xc0) == 0x80) {
    }
    size_t start = *at;
    zx_text_utf8_next(bytes, end, &start, &c);
  } else if (zx_text_utf8_next(bytes, n, at, &c) != ZX_TEXT_OK) {
    ++*at;
  }
  return c > 0x10ffff ? ZX_W16_Any
                      : zx_w16_properties[256u * zx_w16_page[c >> 8] + (c & 255)];
}

static inline int zx_w16_skip(unsigned c) {
  return c == ZX_W16_Extend || c == ZX_W16_Format || c == ZX_W16_ZWJ;
}

static inline int zx_w16_letter(unsigned c) {
  return c == ZX_W16_ALetter || c == ZX_W16_Hebrew_Letter;
}

static inline int zx_w16_word(unsigned c) {
  return zx_w16_letter(c) || c == ZX_W16_Numeric || c == ZX_W16_Katakana ||
         c == ZX_W16_ExtendNumLet;
}

/* A position is committed only after any pending medial punctuation is
 * matched. In reverse, ignored marks attach to the next base on the left. */
static inline size_t zx_w16_scan(const unsigned char *bytes, const uint32_t *points,
                                 size_t n, int reverse) {
  enum {
    start = 64,
    picture,
    pair,
    need_letter,
    need_hebrew,
    need_number,
    after_quote
  };

  unsigned state = start;
  size_t i = reverse ? n : 0, accepted = i;
  int skipped = 0, zwj = 0;
  while (reverse ? i > 0 : i < n) {
    size_t before = i;
    unsigned prop = zx_w16_read(bytes, points, n, &i, reverse), c = prop & 31;
    int join = zwj && (prop & 32);
    zwj = c == ZX_W16_ZWJ;
    if (reverse && state == picture && zwj && before == accepted) {
      state = start;
      accepted = i;
      continue;
    }
    if (zx_w16_skip(c) && (reverse || state != start)) {
      if (state != start) {
        skipped = 1;
      }
      if (state == start ||
          (!reverse && (state < need_letter || state == after_quote))) {
        accepted = i;
      }
      continue;
    }
    if (!reverse && join) {
      state = picture;
    } else if (state == start) {
      if (c == ZX_W16_CR || c == ZX_W16_LF || c == ZX_W16_Newline) {
        if (reverse && before != n) {
          return before;
        }
        if (reverse ? (c == ZX_W16_LF && i) : (c == ZX_W16_CR && i < n)) {
          size_t look = i;
          if (zx_w16_read(bytes, points, n, &look, reverse) ==
              (reverse ? ZX_W16_CR : ZX_W16_LF)) {
            return look;
          }
        }
        return i;
      }
      if (reverse && c == ZX_W16_Single_Quote) {
        state = need_hebrew;
      } else {
        state = reverse && (prop & 32) ? picture : c;
      }
    } else if (state >= need_letter) {
      if (state == need_number   ? c != ZX_W16_Numeric
          : state == need_hebrew ? c != ZX_W16_Hebrew_Letter
                                 : !zx_w16_letter(c)) {
        break;
      }
      state = c;
    } else if (state == ZX_W16_WSegSpace && c == state && !skipped) {
      /* WB3d joins only adjacent spaces. */
    } else if (state == ZX_W16_Regional_Indicator && c == state) {
      if (reverse) {
        size_t look = i;
        int odd = 0;
        while (look) {
          unsigned prev = zx_w16_read(bytes, points, n, &look, 1) & 31;
          if (zx_w16_skip(prev)) {
            continue;
          }
          if (prev != c) {
            break;
          }
          odd ^= 1;
        }
        if (odd) {
          break;
        }
      }
      state = pair;
    } else if (zx_w16_word(state) && zx_w16_word(c) &&
               (state == ZX_W16_ExtendNumLet || c == ZX_W16_ExtendNumLet ||
                (state == ZX_W16_Katakana) == (c == ZX_W16_Katakana))) {
      state = c;
    } else if (state == ZX_W16_Hebrew_Letter && c == ZX_W16_Double_Quote) {
      state = need_hebrew;
      continue;
    } else if (zx_w16_letter(state) &&
               (c == ZX_W16_MidLetter || c == ZX_W16_MidNumLet ||
                c == ZX_W16_Single_Quote)) {
      if (!reverse && state == ZX_W16_Hebrew_Letter && c == ZX_W16_Single_Quote) {
        state = after_quote;
      } else {
        state = need_letter;
        continue;
      }
    } else if (state == ZX_W16_Numeric &&
               (c == ZX_W16_MidNum || c == ZX_W16_MidNumLet ||
                c == ZX_W16_Single_Quote)) {
      state = need_number;
      continue;
    } else {
      break;
    }
    accepted = i;
  }
  return accepted;
}

static inline size_t zx_text_word16(const unsigned char *s, size_t n, int reverse) {
  return zx_w16_scan(s, NULL, n, reverse);
}
#endif
