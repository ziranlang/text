#ifndef ZIRAN_TEXT_PATTERN_H
#define ZIRAN_TEXT_PATTERN_H

#include <ctype.h>
#include <stddef.h>
#include <string.h>

/* Byte-span pattern matching with the Lua 5.1 pattern grammar. No allocation,
   VM values, exceptions or callbacks. Captures borrow the input span. The caller
   owns searching, anchors, result conversion and replacement/iteration policy.
   Character classes use the caller's C locale, as in the original engine.
   See PATTERN-README.md and LUA-LICENSE.txt for reuse and attribution. */
typedef enum {
  ZXP_OK,
  ZXP_BAD_CAPTURE,
  ZXP_UNBALANCED_CAPTURE,
  ZXP_TRAILING_ESCAPE,
  ZXP_UNCLOSED_SET,
  ZXP_BALANCE_ARGS,
  ZXP_CAPTURE_LIMIT,
  ZXP_DEPTH_LIMIT,
  ZXP_FRONTIER_SET,
} ZxTextPatternError;

enum {
  ZXP_MAX_CAPTURES = 32,
  ZXP_MAX_DEPTH = 200,
  ZXP_CAPTURE_UNFINISHED = -1,
  ZXP_CAPTURE_POSITION = -2
};

typedef struct {
  const char *source_start, *source_end, *pattern_end;
  int depth, level;
  ZxTextPatternError error;

  struct {
    const char *start;
    ptrdiff_t length;
  } capture[ZXP_MAX_CAPTURES];
} ZxTextPattern;

static inline const char *zxp_match(ZxTextPattern *m, const char *s, const char *p);

static inline int zxp_check_capture(ZxTextPattern *m, int l) {
  l -= '1';
  if (l < 0 || l >= m->level || m->capture[l].length == ZXP_CAPTURE_UNFINISHED) {
    m->error = ZXP_BAD_CAPTURE;
    return -1;
  }
  return l;
}

static inline int zxp_capture_to_close(ZxTextPattern *m) {
  int level = m->level;
  for (level--; level >= 0; level--) {
    if (m->capture[level].length == ZXP_CAPTURE_UNFINISHED) {
      return level;
    }
  }
  m->error = ZXP_UNBALANCED_CAPTURE;
  return -1;
}

static inline const char *zxp_class_end(ZxTextPattern *m, const char *p) {
  if (*p++ == '%') {
    if (p >= m->pattern_end) {
      m->error = ZXP_TRAILING_ESCAPE;
      return NULL;
    }
    return p + 1;
  }
  if (p[-1] == '[') {
    if (p < m->pattern_end && *p == '^') {
      p++;
    }
    do {
      if (p >= m->pattern_end) {
        m->error = ZXP_UNCLOSED_SET;
        return NULL;
      }
      if (*(p++) == '%' && p < m->pattern_end) {
        p++;
      }
    } while (p < m->pattern_end && *p != ']');
    if (p == m->pattern_end) {
      m->error = ZXP_UNCLOSED_SET;
      return NULL;
    }
    return p + 1;
  }
  return p;
}

static inline int zxp_single_class(int c, int class_letter) {
  int result;
  switch (tolower(class_letter)) {
  case 'a':
    result = isalpha(c);
    break;
  case 'c':
    result = iscntrl(c);
    break;
  case 'd':
    result = isdigit(c);
    break;
  case 'l':
    result = islower(c);
    break;
  case 'p':
    result = ispunct(c);
    break;
  case 's':
    result = isspace(c);
    break;
  case 'u':
    result = isupper(c);
    break;
  case 'w':
    result = isalnum(c);
    break;
  case 'x':
    result = isxdigit(c);
    break;
  case 'z':
    result = c == 0;
    break;
  default:
    return class_letter == c;
  }
  if (isupper(class_letter)) {
    result = !result;
  }
  return result != 0;
}

static inline int zxp_match_set(int c, const char *p, const char *end) {
  int negate = 1;
  if (*(p + 1) == '^') {
    negate = 0;
    p++;
  }
  while (++p < end) {
    if (*p == '%') {
      p++;
      if (zxp_single_class(c, (unsigned char)*p)) {
        return negate;
      }
    } else if (*(p + 1) == '-' && p + 2 < end) {
      p += 2;
      if ((unsigned char)*(p - 2) <= c && c <= (unsigned char)*p) {
        return negate;
      }
    } else if ((unsigned char)*p == c) {
      return negate;
    }
  }
  return !negate;
}

static inline int zxp_single_match(ZxTextPattern *m, const char *s, const char *p,
                                   const char *ep) {
  if (s >= m->source_end) {
    return 0;
  }
  int c = (unsigned char)*s;
  switch (*p) {
  case '.':
    return 1;
  case '%':
    return zxp_single_class(c, (unsigned char)*(p + 1));
  case '[':
    return zxp_match_set(c, p, ep - 1);
  default:
    return (unsigned char)*p == c;
  }
}

static inline const char *zxp_match_balance(ZxTextPattern *m, const char *s,
                                            const char *p) {
  if (m->pattern_end - p < 2) {
    m->error = ZXP_BALANCE_ARGS;
    return NULL;
  }
  if (s >= m->source_end || *s != *p) {
    return NULL;
  }
  int open = *p, close = *(p + 1), count = 1;
  while (++s < m->source_end) {
    if (*s == close) {
      if (--count == 0) {
        return s + 1;
      }
    } else if (*s == open) {
      count++;
    }
  }
  return NULL;
}

static inline const char *zxp_max_expand(ZxTextPattern *m, const char *s, const char *p,
                                         const char *ep) {
  ptrdiff_t i = 0;
  while (zxp_single_match(m, s + i, p, ep)) {
    i++;
  }
  while (i >= 0) {
    const char *result = zxp_match(m, s + i, ep + 1);
    if (result || m->error) {
      return result;
    }
    i--;
  }
  return NULL;
}

static inline const char *zxp_min_expand(ZxTextPattern *m, const char *s, const char *p,
                                         const char *ep) {
  for (;;) {
    const char *result = zxp_match(m, s, ep + 1);
    if (result || m->error) {
      return result;
    }
    if (zxp_single_match(m, s, p, ep)) {
      s++;
    } else {
      return NULL;
    }
  }
}

static inline const char *zxp_start_capture(ZxTextPattern *m, const char *s,
                                            const char *p, int what) {
  if (m->level >= ZXP_MAX_CAPTURES) {
    m->error = ZXP_CAPTURE_LIMIT;
    return NULL;
  }
  m->capture[m->level].start = s;
  m->capture[m->level].length = what;
  m->level++;
  const char *result = zxp_match(m, s, p);
  if (!result) {
    m->level--;
  }
  return result;
}

static inline const char *zxp_end_capture(ZxTextPattern *m, const char *s,
                                          const char *p) {
  int l = zxp_capture_to_close(m);
  if (l < 0) {
    return NULL;
  }
  m->capture[l].length = s - m->capture[l].start;
  const char *result = zxp_match(m, s, p);
  if (!result) {
    m->capture[l].length = ZXP_CAPTURE_UNFINISHED;
  }
  return result;
}

static inline const char *zxp_match_capture(ZxTextPattern *m, const char *s, int l) {
  l = zxp_check_capture(m, l);
  if (l < 0) {
    return NULL;
  }
  size_t length = (size_t)m->capture[l].length;
  if ((size_t)(m->source_end - s) >= length &&
      !memcmp(m->capture[l].start, s, length)) {
    return s + length;
  }
  return NULL;
}

static inline const char *zxp_match(ZxTextPattern *m, const char *s, const char *p) {
  if (m->error) {
    return NULL;
  }
  if (++m->depth > ZXP_MAX_DEPTH) {
    m->error = ZXP_DEPTH_LIMIT;
    return NULL;
  }
  const char *result = NULL;
  for (;;) {
    if (p == m->pattern_end) {
      result = s;
      break;
    }
    if (*p == '(') {
      result = p + 1 < m->pattern_end && *(p + 1) == ')'
                   ? zxp_start_capture(m, s, p + 2, ZXP_CAPTURE_POSITION)
                   : zxp_start_capture(m, s, p + 1, ZXP_CAPTURE_UNFINISHED);
      break;
    }
    if (*p == ')') {
      result = zxp_end_capture(m, s, p + 1);
      break;
    }
    if (*p == '$' && p + 1 == m->pattern_end) {
      result = s == m->source_end ? s : NULL;
      break;
    }
    if (*p == '%' && p + 1 < m->pattern_end && *(p + 1) == 'b') {
      s = zxp_match_balance(m, s, p + 2);
      if (s) {
        p += 4;
        continue;
      }
      result = NULL;
      break;
    }
    if (*p == '%' && p + 1 < m->pattern_end && *(p + 1) == 'f') {
      p += 2;
      if (p == m->pattern_end || *p != '[') {
        m->error = ZXP_FRONTIER_SET;
        return NULL;
      }
      const char *ep = zxp_class_end(m, p);
      if (!ep) {
        break;
      }
      int previous = s == m->source_start ? 0 : (unsigned char)*(s - 1);
      int current = s < m->source_end ? (unsigned char)*s : 0;
      if (!zxp_match_set(previous, p, ep - 1) && zxp_match_set(current, p, ep - 1)) {
        p = ep;
        continue;
      }
      result = NULL;
      break;
    }
    if (*p == '%' && p + 1 < m->pattern_end && isdigit((unsigned char)*(p + 1))) {
      s = zxp_match_capture(m, s, (unsigned char)*(p + 1));
      if (s) {
        p += 2;
        continue;
      }
      result = NULL;
      break;
    }
    const char *ep = zxp_class_end(m, p);
    if (!ep) {
      break;
    }
    int matched = zxp_single_match(m, s, p, ep);
    char quantifier = ep < m->pattern_end ? *ep : 0;
    if (quantifier == '?') {
      if (matched) {
        result = zxp_match(m, s + 1, ep + 1);
        if (result || m->error) {
          break;
        }
      }
      p = ep + 1;
      continue;
    }
    if (quantifier == '*') {
      result = zxp_max_expand(m, s, p, ep);
      break;
    }
    if (quantifier == '+') {
      result = matched ? zxp_max_expand(m, s + 1, p, ep) : NULL;
      break;
    }
    if (quantifier == '-') {
      result = zxp_min_expand(m, s, p, ep);
      break;
    }
    if (!matched) {
      result = NULL;
      break;
    }
    s++;
    p = ep;
  }
  m->depth--;
  return result;
}

/* Match once at s. All pointers must refer to their indicated spans; no
   trailing NUL is needed. A NULL result with error == ZXP_OK means no match.
   State can be reused for each search position and independent callers. */
static inline const char *zx_text_pattern_at(ZxTextPattern *m, const char *s,
                                             const char *p) {
  m->error = ZXP_OK;
  m->depth = 0;
  m->level = 0;
  const char *end = zxp_match(m, s, p);
  return m->error ? NULL : end;
}

#endif
