#ifndef ZIRAN_TEXT_REGEX_H
#define ZIRAN_TEXT_REGEX_H

#include "ziran_text.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* Byte-oriented regular expressions. The caller owns a compiled program and
   can reuse it for independent searches, including inputs with embedded NULs. */
enum {
  ZX_REGEX_IGNORECASE = 1,
  ZX_REGEX_MULTILINE = 2,
  ZX_REGEX_DOTALL = 4,
  ZX_REGEX_VERBOSE = 8,
  ZX_REGEX_WORD_EDGES = 16
};

/* Options for a single search. Keep the compiled expression immutable. */
enum {
  ZX_REGEX_LONGEST = 1,
  ZX_REGEX_NOTBOL = 2,
  ZX_REGEX_NOTEOL = 4,
  ZX_REGEX_STRICT_END = 8,
  ZX_REGEX_REPEAT_CAPTURES = 16
};

typedef enum {
  ZX_REGEX_OK,
  ZX_REGEX_NO_MEMORY,
  ZX_REGEX_STEP_LIMIT,
  ZX_REGEX_TOO_COMPLEX,
  ZX_REGEX_BAD_ESCAPE,
  ZX_REGEX_SHORT_HEX_ESCAPE,
  ZX_REGEX_TOO_MANY_CLASSES,
  ZX_REGEX_BAD_CLASS_ESCAPE,
  ZX_REGEX_BAD_RANGE,
  ZX_REGEX_UNCLOSED_CLASS,
  ZX_REGEX_UNCLOSED_NAME,
  ZX_REGEX_TOO_MANY_GROUPS,
  ZX_REGEX_BAD_EXTENSION,
  ZX_REGEX_UNCLOSED_GROUP,
  ZX_REGEX_BAD_REPEAT,
  ZX_REGEX_UNBALANCED_GROUP
} ZxRegexError;

#define ZX_REGEX_MAX_GROUPS 32
#define ZX_REGEX_MAX_DEPTH 96
#define ZX_REGEX_MAX_NODES 2048
#define ZX_REGEX_MAX_CLASSES 128
#define ZX_REGEX_MAX_STEPS 200000

typedef enum {
  ZX_REGEX_OP_EMPTY = 0,
  ZX_REGEX_OP_LITERAL,
  ZX_REGEX_OP_ANY,
  ZX_REGEX_OP_CLASS,
  ZX_REGEX_OP_ANCHOR_BOL,
  ZX_REGEX_OP_ANCHOR_EOL,
  ZX_REGEX_OP_ANCHOR_BOS,
  ZX_REGEX_OP_ANCHOR_EOS,
  ZX_REGEX_OP_WORD_BOUNDARY,
  ZX_REGEX_OP_NON_WORD_BOUNDARY,
  ZX_REGEX_OP_WORD_START,
  ZX_REGEX_OP_WORD_END,
  ZX_REGEX_OP_GROUP_START,
  ZX_REGEX_OP_GROUP_END,
  ZX_REGEX_OP_BACKREF,
  ZX_REGEX_OP_SPLIT,
  ZX_REGEX_OP_PROGRESS,
  ZX_REGEX_OP_MATCH
} ZxRegexOp;

typedef struct {
  uint32_t bitmap[8];
  int negated;
} ZxRegexClass;

typedef struct {
  ZxRegexOp op;
  int ch;
  int cls_index;
  int group;
  int out;
  int out1;
} ZxRegexNode;

typedef struct {
  ZxRegexNode nodes[ZX_REGEX_MAX_NODES];
  int node_count;
  ZxRegexClass classes[ZX_REGEX_MAX_CLASSES];
  int class_count;
  int group_count;
  /* A repeated group retains its original subgraph across counted copies. */
  int group_limit[ZX_REGEX_MAX_GROUPS];
  int group_entry[ZX_REGEX_MAX_GROUPS];
  int group_exit[ZX_REGEX_MAX_GROUPS];
  int group_repeat[ZX_REGEX_MAX_GROUPS];
  char *group_names[ZX_REGEX_MAX_GROUPS];
  int flags;
  int entry;
} ZxRegex;

typedef struct {
  int start[ZX_REGEX_MAX_GROUPS];
  int end[ZX_REGEX_MAX_GROUPS];
  int steps, last;
  int first[ZX_REGEX_MAX_GROUPS], iterations[ZX_REGEX_MAX_GROUPS];
  ZxRegexError error;
} ZxRegexMatch;

static inline int zx_regex_is_word_char(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
         c == '_';
}

static inline int zx_regex_is_space_char(int c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

static inline int zx_regex_is_digit_char(int c) {
  return c >= '0' && c <= '9';
}

static inline void zx_regex_class_set(ZxRegexClass *c, int byte) {
  if (byte >= 0 && byte < 256) {
    c->bitmap[byte >> 5] |= (1u << (byte & 31));
  }
}

static inline int zx_regex_class_test(const ZxRegexClass *c, int byte, int icase) {
  if (byte < 0 || byte >= 256) {
    return 0;
  }
  int hit = (int)((c->bitmap[byte >> 5] >> (byte & 31)) & 1u);
  if (!hit && icase) {
    int lo = zx_text_fold_ascii(byte);
    int hi = (byte >= 'a' && byte <= 'z') ? byte - 32 : byte;
    hit = (int)(((c->bitmap[lo >> 5] >> (lo & 31)) & 1u) ||
                ((c->bitmap[hi >> 5] >> (hi & 31)) & 1u));
  }
  return c->negated ? !hit : hit;
}

static inline void zx_regex_class_escape(ZxRegexClass *c, int code) {
  for (int b = 0; b < 256; b++) {
    int match = 0;
    if (code == 'd') {
      match = zx_regex_is_digit_char(b);
    } else if (code == 'D') {
      match = !zx_regex_is_digit_char(b);
    } else if (code == 'w') {
      match = zx_regex_is_word_char(b);
    } else if (code == 'W') {
      match = !zx_regex_is_word_char(b);
    } else if (code == 's') {
      match = zx_regex_is_space_char(b);
    } else if (code == 'S') {
      match = !zx_regex_is_space_char(b);
    }
    if (match) {
      zx_regex_class_set(c, b);
    }
  }
}

typedef struct {
  int start;
  int end;
} ZxRegexFragment;

typedef struct {
  ZxRegex *prog;
  const char *pat;
  size_t len;
  size_t pos;
  int depth;
  ZxRegexError error;
} ZxRegexParser;

static inline int zx_regex_fail_parse(ZxRegexParser *rp, ZxRegexError error) {
  rp->error = error;
  return -1;
}

static inline ZxRegexFragment zx_regex_fail_fragment(ZxRegexParser *rp,
                                                     ZxRegexError error) {
  rp->error = error;
  return (ZxRegexFragment){-1, -1};
}

static inline int zx_regex_emit_node(ZxRegexParser *rp, ZxRegexOp op) {
  ZxRegex *p = rp->prog;
  if (p->node_count >= ZX_REGEX_MAX_NODES) {
    return zx_regex_fail_parse(rp, ZX_REGEX_TOO_COMPLEX);
  }
  int idx = p->node_count++;
  p->nodes[idx].op = op;
  p->nodes[idx].out = -1;
  p->nodes[idx].out1 = -1;
  return idx;
}

static inline void zx_regex_skip_verbose(ZxRegexParser *rp) {
  if (!(rp->prog->flags & ZX_REGEX_VERBOSE)) {
    return;
  }
  while (rp->pos < rp->len) {
    char c = rp->pat[rp->pos];
    if (zx_regex_is_space_char((unsigned char)c)) {
      rp->pos++;
    } else if (c == '#') {
      while (rp->pos < rp->len && rp->pat[rp->pos] != '\n') {
        rp->pos++;
      }
    } else {
      break;
    }
  }
}

static inline ZxRegexFragment zx_regex_parse_alt(ZxRegexParser *rp);

static inline int zx_regex_parse_escape_char(ZxRegexParser *rp) {
  if (rp->pos >= rp->len) {
    return zx_regex_fail_parse(rp, ZX_REGEX_BAD_ESCAPE);
  }
  unsigned char c = (unsigned char)rp->pat[rp->pos++];
  switch (c) {
  case 'n':
    return '\n';
  case 'r':
    return '\r';
  case 't':
    return '\t';
  case 'f':
    return '\f';
  case 'v':
    return '\v';
  case 'a':
    return '\a';
  case 'x': {
    if (rp->pos + 2 > rp->len) {
      return zx_regex_fail_parse(rp, ZX_REGEX_SHORT_HEX_ESCAPE);
    }
    int byte = 0;
    for (int i = 0; i < 2; i++) {
      int digit = zx_text_fold_ascii((unsigned char)rp->pat[rp->pos++]);
      if (zx_regex_is_digit_char(digit)) {
        byte = 16 * byte + digit - '0';
      } else if (digit >= 'a' && digit <= 'f') {
        byte = 16 * byte + digit - 'a' + 10;
      } else {
        return zx_regex_fail_parse(rp, ZX_REGEX_SHORT_HEX_ESCAPE);
      }
    }
    return byte;
  }
  default:
    return c;
  }
}

static inline int zx_regex_parse_class(ZxRegexParser *rp) {
  if (rp->prog->class_count >= ZX_REGEX_MAX_CLASSES) {
    return zx_regex_fail_parse(rp, ZX_REGEX_TOO_MANY_CLASSES);
  }
  int idx = rp->prog->class_count++;
  ZxRegexClass *c = &rp->prog->classes[idx];
  memset(c, 0, sizeof(*c));
  if (rp->pos < rp->len && rp->pat[rp->pos] == '^') {
    c->negated = 1;
    rp->pos++;
  }
  int first = 1;
  while (rp->pos < rp->len) {
    unsigned char ch = (unsigned char)rp->pat[rp->pos];
    if (ch == ']' && !first) {
      rp->pos++;
      return idx;
    }
    first = 0;
    rp->pos++;
    int val = ch;
    if (ch == '\\') {
      if (rp->pos >= rp->len) {
        return zx_regex_fail_parse(rp, ZX_REGEX_BAD_CLASS_ESCAPE);
      }
      unsigned char esc = (unsigned char)rp->pat[rp->pos];
      if (esc == 'd' || esc == 'D' || esc == 'w' || esc == 'W' || esc == 's' ||
          esc == 'S') {
        rp->pos++;
        zx_regex_class_escape(c, esc);
        continue;
      }
      val = zx_regex_parse_escape_char(rp);
      if (val < 0) {
        return -1;
      }
    }
    if (rp->pos + 1 < rp->len && rp->pat[rp->pos] == '-' &&
        rp->pat[rp->pos + 1] != ']') {
      rp->pos++;
      int end = (unsigned char)rp->pat[rp->pos++];
      if (end == '\\') {
        end = zx_regex_parse_escape_char(rp);
        if (end < 0) {
          return -1;
        }
      }
      if (end < val) {
        return zx_regex_fail_parse(rp, ZX_REGEX_BAD_RANGE);
      }
      for (int b = val; b <= end; b++) {
        zx_regex_class_set(c, b);
      }
    } else {
      zx_regex_class_set(c, val);
    }
  }
  return zx_regex_fail_parse(rp, ZX_REGEX_UNCLOSED_CLASS);
}

static inline int zx_regex_parse_int_digits(ZxRegexParser *rp, int *out) {
  size_t start = rp->pos;
  int v = 0;
  while (rp->pos < rp->len && zx_regex_is_digit_char((unsigned char)rp->pat[rp->pos])) {
    int digit = rp->pat[rp->pos++] - '0';
    /* Anything larger already exceeds the program's node budget. */
    if (v <= ZX_REGEX_MAX_NODES) {
      v = v * 10 + digit;
    }
  }
  if (rp->pos == start) {
    return 0;
  }
  *out = v;
  return 1;
}

static inline ZxRegexFragment zx_regex_parse_atom(ZxRegexParser *rp) {
  zx_regex_skip_verbose(rp);
  if (rp->pos >= rp->len) {
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
    return (ZxRegexFragment){n, n};
  }
  unsigned char ch = (unsigned char)rp->pat[rp->pos++];
  if (ch == '.') {
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_ANY);
    return (ZxRegexFragment){n, n};
  }
  if (ch == '^') {
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_ANCHOR_BOL);
    return (ZxRegexFragment){n, n};
  }
  if (ch == '$') {
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_ANCHOR_EOL);
    return (ZxRegexFragment){n, n};
  }
  if (ch == '[') {
    int cls = zx_regex_parse_class(rp);
    if (cls < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_CLASS);
    if (n < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    rp->prog->nodes[n].cls_index = cls;
    return (ZxRegexFragment){n, n};
  }
  if (ch == '\\') {
    if (rp->pos >= rp->len) {
      return zx_regex_fail_fragment(rp, ZX_REGEX_BAD_ESCAPE);
    }
    unsigned char esc = (unsigned char)rp->pat[rp->pos];
    if ((rp->prog->flags & ZX_REGEX_WORD_EDGES) && (esc == '<' || esc == '>')) {
      rp->pos++;
      int n = zx_regex_emit_node(rp, esc == '<' ? ZX_REGEX_OP_WORD_START
                                                : ZX_REGEX_OP_WORD_END);
      return (ZxRegexFragment){n, n};
    }
    if (esc == 'A') {
      rp->pos++;
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_ANCHOR_BOS);
      return (ZxRegexFragment){n, n};
    }
    if (esc == 'Z') {
      rp->pos++;
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_ANCHOR_EOS);
      return (ZxRegexFragment){n, n};
    }
    if (esc == 'b') {
      rp->pos++;
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_WORD_BOUNDARY);
      return (ZxRegexFragment){n, n};
    }
    if (esc == 'B') {
      rp->pos++;
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_NON_WORD_BOUNDARY);
      return (ZxRegexFragment){n, n};
    }
    if (esc == 'd' || esc == 'D' || esc == 'w' || esc == 'W' || esc == 's' ||
        esc == 'S') {
      rp->pos++;
      if (rp->prog->class_count >= ZX_REGEX_MAX_CLASSES) {
        return zx_regex_fail_fragment(rp, ZX_REGEX_TOO_MANY_CLASSES);
      }
      int idx = rp->prog->class_count++;
      memset(&rp->prog->classes[idx], 0, sizeof(ZxRegexClass));
      zx_regex_class_escape(&rp->prog->classes[idx], esc);
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_CLASS);
      if (n < 0) {
        return (ZxRegexFragment){-1, -1};
      }
      rp->prog->nodes[n].cls_index = idx;
      return (ZxRegexFragment){n, n};
    }
    if (esc >= '1' && esc <= '9') {
      rp->pos++;
      int n = zx_regex_emit_node(rp, ZX_REGEX_OP_BACKREF);
      if (n < 0) {
        return (ZxRegexFragment){-1, -1};
      }
      rp->prog->nodes[n].group = esc - '0';
      return (ZxRegexFragment){n, n};
    }
    int lit = zx_regex_parse_escape_char(rp);
    if (lit < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    int n = zx_regex_emit_node(rp, ZX_REGEX_OP_LITERAL);
    if (n < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    rp->prog->nodes[n].ch = lit;
    return (ZxRegexFragment){n, n};
  }
  if (ch == '(') {
    int capturing = 1;
    int grp = 0;
    if (rp->pos < rp->len && rp->pat[rp->pos] == '?') {
      rp->pos++;
      if (rp->pos < rp->len && rp->pat[rp->pos] == ':') {
        rp->pos++;
        capturing = 0;
      } else if (rp->pos + 1 < rp->len && rp->pat[rp->pos] == 'P' &&
                 rp->pat[rp->pos + 1] == '<') {
        rp->pos += 2;
        size_t ns = rp->pos;
        while (rp->pos < rp->len && rp->pat[rp->pos] != '>') {
          rp->pos++;
        }
        if (rp->pos >= rp->len) {
          return zx_regex_fail_fragment(rp, ZX_REGEX_UNCLOSED_NAME);
        }
        size_t nlen = rp->pos - ns;
        rp->pos++;
        grp = ++rp->prog->group_count;
        if (grp >= ZX_REGEX_MAX_GROUPS) {
          return zx_regex_fail_fragment(rp, ZX_REGEX_TOO_MANY_GROUPS);
        }
        rp->prog->group_names[grp] = (char *)malloc(nlen + 1);
        if (!rp->prog->group_names[grp]) {
          return zx_regex_fail_fragment(rp, ZX_REGEX_NO_MEMORY);
        }
        memcpy(rp->prog->group_names[grp], rp->pat + ns, nlen);
        rp->prog->group_names[grp][nlen] = 0;
      } else if (rp->pos < rp->len && rp->pat[rp->pos] == '#') {
        while (rp->pos < rp->len && rp->pat[rp->pos] != ')') {
          rp->pos++;
        }
        if (rp->pos < rp->len) {
          rp->pos++;
        }
        int n = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
        return (ZxRegexFragment){n, n};
      } else {
        return zx_regex_fail_fragment(rp, ZX_REGEX_BAD_EXTENSION);
      }
    } else {
      grp = ++rp->prog->group_count;
      if (grp >= ZX_REGEX_MAX_GROUPS) {
        return zx_regex_fail_fragment(rp, ZX_REGEX_TOO_MANY_GROUPS);
      }
    }
    if (rp->depth >= ZX_REGEX_MAX_DEPTH) {
      return zx_regex_fail_fragment(rp, ZX_REGEX_TOO_COMPLEX);
    }
    rp->depth++;
    ZxRegexFragment inner = zx_regex_parse_alt(rp);
    rp->depth--;
    if (inner.start < 0) {
      return inner;
    }
    zx_regex_skip_verbose(rp);
    if (rp->pos >= rp->len || rp->pat[rp->pos] != ')') {
      return zx_regex_fail_fragment(rp, ZX_REGEX_UNCLOSED_GROUP);
    }
    rp->pos++;
    if (!capturing) {
      return inner;
    }
    int gs = zx_regex_emit_node(rp, ZX_REGEX_OP_GROUP_START);
    if (gs < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    int ge = zx_regex_emit_node(rp, ZX_REGEX_OP_GROUP_END);
    if (ge < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    rp->prog->group_limit[grp] = rp->prog->group_count;
    rp->prog->group_entry[grp] = gs;
    rp->prog->group_exit[grp] = ge;
    rp->prog->nodes[gs].group = grp;
    rp->prog->nodes[ge].group = grp;
    rp->prog->nodes[gs].out = inner.start;
    rp->prog->nodes[inner.end].out = ge;
    return (ZxRegexFragment){gs, ge};
  }
  int n = zx_regex_emit_node(rp, ZX_REGEX_OP_LITERAL);
  if (n < 0) {
    return (ZxRegexFragment){-1, -1};
  }
  rp->prog->nodes[n].ch = ch;
  return (ZxRegexFragment){n, n};
}

/* An atom occupies a contiguous node range, even for nested alternatives.
   Copy its edges for counted repetitions, sharing classes and capture IDs. */
static inline ZxRegexFragment
zx_regex_copy_atom(ZxRegexParser *rp, ZxRegexFragment atom, int first, int count) {
  ZxRegex *p = rp->prog;
  if (count > ZX_REGEX_MAX_NODES - p->node_count) {
    return zx_regex_fail_fragment(rp, ZX_REGEX_TOO_COMPLEX);
  }
  int offset = p->node_count - first;
  for (int i = first; i < first + count; i++) {
    ZxRegexNode *node = &p->nodes[p->node_count++];
    *node = p->nodes[i];
    if (i == atom.end) {
      node->out = -1;
    } else if (node->out >= 0) {
      node->out += offset;
    }
    if (node->out1 >= 0) {
      node->out1 += offset;
    }
  }
  return (ZxRegexFragment){atom.start + offset, atom.end + offset};
}

/* A missing or incomplete count is a literal brace. */
static inline int zx_regex_repeat_bounds(ZxRegexParser *rp, int *min, int *max) {
  if (rp->pos == rp->len) {
    return 0;
  }
  size_t saved = rp->pos;
  char token = rp->pat[rp->pos++];
  if (token == '*' || token == '+' || token == '?') {
    *min = token == '+' ? 1 : 0;
    *max = token == '?' ? 1 : -1;
    return 1;
  }
  if (token == '{' && zx_regex_parse_int_digits(rp, min)) {
    *max = *min;
    if (rp->pos < rp->len && rp->pat[rp->pos] == ',') {
      rp->pos++;
      if (!zx_regex_parse_int_digits(rp, max)) {
        *max = -1;
      }
    }
    if (rp->pos < rp->len && rp->pat[rp->pos] == '}') {
      rp->pos++;
      return 1;
    }
  }
  rp->pos = saved;
  return 0;
}

static inline ZxRegexFragment zx_regex_parse_piece(ZxRegexParser *rp) {
  ZxRegex *p = rp->prog;
  int first = p->node_count;
  ZxRegexFragment atom = zx_regex_parse_atom(rp);
  if (atom.start < 0) {
    return atom;
  }
  int count = p->node_count - first;
  zx_regex_skip_verbose(rp);
  int min, max;
  if (!zx_regex_repeat_bounds(rp, &min, &max)) {
    return atom;
  }
  if (max >= 0 && max < min) {
    return zx_regex_fail_fragment(rp, ZX_REGEX_BAD_REPEAT);
  }
  int lazy = rp->pos < rp->len && rp->pat[rp->pos] == '?';
  if (lazy) {
    rp->pos++;
  }
  if (p->nodes[atom.start].op == ZX_REGEX_OP_GROUP_START) {
    p->group_repeat[p->nodes[atom.start].group] = max;
  }
  if (max == 0) {
    int empty = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
    return (ZxRegexFragment){empty, empty};
  }
  ZxRegexFragment last = atom;
  int start = atom.start;
  for (int i = 1; i < min; i++) {
    ZxRegexFragment copy = zx_regex_copy_atom(rp, atom, first, count);
    if (copy.start < 0) {
      return copy;
    }
    p->nodes[last.end].out = copy.start;
    last = copy;
  }
  if (min == max) {
    return (ZxRegexFragment){start, last.end};
  }
  int end = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
  if (end < 0) {
    return (ZxRegexFragment){-1, -1};
  }
  if (max < 0) {
    /* Loop through the final required copy, or enter at the choice for '*'. */
    int split = zx_regex_emit_node(rp, ZX_REGEX_OP_SPLIT);
    int guard = zx_regex_emit_node(rp, ZX_REGEX_OP_PROGRESS);
    if (split < 0 || guard < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    p->nodes[split].out = lazy ? end : guard;
    p->nodes[split].out1 = lazy ? guard : end;
    p->nodes[guard].out = last.start;
    p->nodes[last.end].out = split;
    return (ZxRegexFragment){min ? start : split, end};
  }
  /* Optional copies share the same exit. */
  for (int i = min; i < max; i++) {
    ZxRegexFragment next = i ? zx_regex_copy_atom(rp, atom, first, count) : atom;
    if (next.start < 0) {
      return next;
    }
    int split = zx_regex_emit_node(rp, ZX_REGEX_OP_SPLIT);
    if (split < 0) {
      return (ZxRegexFragment){-1, -1};
    }
    p->nodes[split].out = lazy ? end : next.start;
    p->nodes[split].out1 = lazy ? next.start : end;
    if (i == 0) {
      start = split;
    } else {
      p->nodes[last.end].out = split;
    }
    last = next;
  }
  p->nodes[last.end].out = end;
  return (ZxRegexFragment){start, end};
}

static inline ZxRegexFragment zx_regex_parse_seq(ZxRegexParser *rp) {
  int head = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
  if (head < 0) {
    return (ZxRegexFragment){-1, -1};
  }
  int tail = head;
  while (rp->pos < rp->len) {
    zx_regex_skip_verbose(rp);
    if (rp->pos >= rp->len) {
      break;
    }
    char c = rp->pat[rp->pos];
    if (c == '|' || c == ')') {
      break;
    }
    ZxRegexFragment piece = zx_regex_parse_piece(rp);
    if (piece.start < 0) {
      return piece;
    }
    rp->prog->nodes[tail].out = piece.start;
    tail = piece.end;
  }
  return (ZxRegexFragment){head, tail};
}

static inline ZxRegexFragment zx_regex_parse_alt(ZxRegexParser *rp) {
  ZxRegexFragment left = zx_regex_parse_seq(rp);
  if (left.start < 0) {
    return left;
  }
  zx_regex_skip_verbose(rp);
  if (rp->pos >= rp->len || rp->pat[rp->pos] != '|') {
    return left;
  }
  int end = zx_regex_emit_node(rp, ZX_REGEX_OP_EMPTY);
  if (end < 0) {
    return (ZxRegexFragment){-1, -1};
  }
  int cur = zx_regex_emit_node(rp, ZX_REGEX_OP_SPLIT);
  if (cur < 0) {
    return (ZxRegexFragment){-1, -1};
  }
  int first = cur;
  rp->prog->nodes[cur].out = left.start;
  rp->prog->nodes[left.end].out = end;
  while (rp->pos < rp->len && rp->pat[rp->pos] == '|') {
    rp->pos++;
    ZxRegexFragment branch = zx_regex_parse_seq(rp);
    if (branch.start < 0) {
      return branch;
    }
    zx_regex_skip_verbose(rp);
    if (rp->pos < rp->len && rp->pat[rp->pos] == '|') {
      int next_split = zx_regex_emit_node(rp, ZX_REGEX_OP_SPLIT);
      if (next_split < 0) {
        return (ZxRegexFragment){-1, -1};
      }
      rp->prog->nodes[cur].out1 = next_split;
      rp->prog->nodes[next_split].out = branch.start;
      rp->prog->nodes[branch.end].out = end;
      cur = next_split;
    } else {
      rp->prog->nodes[cur].out1 = branch.start;
      rp->prog->nodes[branch.end].out = end;
    }
  }
  return (ZxRegexFragment){first, end};
}

static inline void zx_regex_free(ZxRegex *p) {
  if (p) {
    for (int i = 0; i < ZX_REGEX_MAX_GROUPS; i++) {
      free(p->group_names[i]);
    }
    free(p);
  }
}

/* Diagnostics belong to the caller. Discard partially built programs before
   returning, including names allocated by nested capture groups. */
static inline ZxRegex *zx_regex_compile(const char *pat, size_t len, int flags,
                                        ZxRegexError *error) {
  ZxRegex *p = calloc(1, sizeof(ZxRegex));
  if (!p) {
    if (error) {
      *error = ZX_REGEX_NO_MEMORY;
    }
    return NULL;
  }
  p->flags = flags;
  ZxRegexParser rp = {p, pat, len, 0, 0, ZX_REGEX_OK};
  ZxRegexFragment root = zx_regex_parse_alt(&rp);
  if (!rp.error && rp.pos < len) {
    rp.error = ZX_REGEX_UNBALANCED_GROUP;
  }
  if (!rp.error) {
    p->entry = root.start;
    p->nodes[root.end].out = zx_regex_emit_node(&rp, ZX_REGEX_OP_MATCH);
  }
  if (error) {
    *error = rp.error;
  }
  if (rp.error) {
    zx_regex_free(p);
    return NULL;
  }
  return p;
}

/* Backtracking stores decisions and capture changes, never a call per byte.
   A frame for a split remembers where to try the second path. A capture
   frame restores one offset and the previously closed group on failure. */
typedef struct {
  int node, pos, saved, last;
} ZxRegexFrame;

typedef struct {
  ZxRegexFrame *frames;
  int count, capacity;
} ZxRegexStack;

static inline int zx_regex_push(ZxRegexStack *stack, int node, int pos, int saved,
                                int last) {
  if (stack->count == stack->capacity) {
    int capacity = stack->capacity ? 2 * stack->capacity : 32;
    ZxRegexFrame *frames = realloc(stack->frames, (size_t)capacity * sizeof(*frames));
    if (!frames) {
      return 0;
    }
    stack->frames = frames;
    stack->capacity = capacity;
  }
  stack->frames[stack->count++] = (ZxRegexFrame){node, pos, saved, last};
  return 1;
}

static inline int zx_regex_backtrack(const ZxRegex *p, ZxRegexStack *stack,
                                     ZxRegexMatch *st, int *pos) {
  while (stack->count) {
    ZxRegexFrame f = stack->frames[--stack->count];
    const ZxRegexNode *n = &p->nodes[f.node];
    if (n->op == ZX_REGEX_OP_SPLIT) {
      *pos = f.pos;
      return n->out1;
    }
    if (n->op == ZX_REGEX_OP_GROUP_START) {
      st->iterations[n->group]--;
      st->start[n->group] = f.saved;
    } else if (n->op == ZX_REGEX_OP_GROUP_END) {
      st->end[n->group] = f.saved;
      st->last = f.last;
    }
  }
  return -1;
}

/* A repeat can take its empty branch once at each position. Only frames
   since the last consumed byte can contain a cycle at this position. */
static inline int zx_regex_reentered(const ZxRegexStack *stack, int node, int pos) {
  for (int i = stack->count - 1; i >= 0 && stack->frames[i].pos == pos; i--) {
    if (stack->frames[i].node == node) {
      return 1;
    }
  }
  return 0;
}

static inline int zx_regex_equal(int a, int b, int flags) {
  return (flags & ZX_REGEX_IGNORECASE) ? zx_text_fold_ascii(a) == zx_text_fold_ascii(b)
                                       : a == b;
}

/* At the earliest starting byte prefer the longest complete span. When two
   paths tie, compare the captures in opening order. A different start may
   reflect a later iteration of a repeated group, so retain its greedy order. */
static inline int zx_regex_longer(const ZxRegexMatch *next, const ZxRegexMatch *best,
                                  const ZxRegex *p, int options) {
  for (int i = 0; i <= p->group_count; i++) {
    if ((options & ZX_REGEX_REPEAT_CAPTURES) && p->group_repeat[i] > 1) {
      if (next->iterations[i] != best->iterations[i]) {
        return next->iterations[i] > best->iterations[i];
      }
      if (next->start[i] != best->start[i]) {
        return next->start[i] > best->start[i];
      }
    }
    if (next->start[i] != best->start[i]) {
      return 0;
    }
    if (next->end[i] != best->end[i]) {
      return next->end[i] > best->end[i];
    }
  }
  return 0;
}

static inline int zx_regex_execute_range(const ZxRegex *p, const char *str, int len,
                                         int pos, int fullmatch, ZxRegexMatch *st,
                                         ZxRegexStack *stack, int options, int group,
                                         int limit) {
  if (group < 0 || group > p->group_count || limit < pos || limit > len || pos < 0) {
    return 0;
  }
  int node = group ? p->group_entry[group] : p->entry;
  int stop = group ? p->nodes[p->group_exit[group]].out : -1;
  int found = 0;
  ZxRegexMatch best;
  stack->count = 0;
  while (node >= 0) {
    if (++st->steps > ZX_REGEX_MAX_STEPS) {
      st->error = ZX_REGEX_STEP_LIMIT;
      return 0;
    }
    const ZxRegexNode *n = &p->nodes[node];
    int ok = 1;
    switch (node == stop ? ZX_REGEX_OP_MATCH : n->op) {
    case ZX_REGEX_OP_MATCH:
      if (!fullmatch || pos == len) {
        st->end[0] = pos;
        if (!(options & ZX_REGEX_LONGEST)) {
          return 1;
        }
        if (!found || zx_regex_longer(st, &best, p, options)) {
          best = *st;
          found = 1;
        }
      }
      ok = 0;
      break;
    case ZX_REGEX_OP_EMPTY:
      break;
    case ZX_REGEX_OP_LITERAL:
      ok = pos < limit && zx_regex_equal((unsigned char)str[pos], n->ch, p->flags);
      pos += ok;
      break;
    case ZX_REGEX_OP_ANY:
      ok = pos < limit && ((p->flags & ZX_REGEX_DOTALL) || str[pos] != '\n');
      pos += ok;
      break;
    case ZX_REGEX_OP_CLASS:
      ok = pos < limit &&
           zx_regex_class_test(&p->classes[n->cls_index], (unsigned char)str[pos],
                               p->flags & ZX_REGEX_IGNORECASE);
      pos += ok;
      break;
    case ZX_REGEX_OP_ANCHOR_BOL:
      ok = pos == 0 ? !(options & ZX_REGEX_NOTBOL)
                    : (p->flags & ZX_REGEX_MULTILINE) && str[pos - 1] == '\n';
      break;
    case ZX_REGEX_OP_ANCHOR_EOL:
      ok = pos == len ? !(options & ZX_REGEX_NOTEOL)
                      : str[pos] == '\n' &&
                            ((p->flags & ZX_REGEX_MULTILINE) ||
                             (!(options & ZX_REGEX_STRICT_END) && pos == len - 1));
      break;
    case ZX_REGEX_OP_ANCHOR_BOS:
      ok = pos == 0;
      break;
    case ZX_REGEX_OP_ANCHOR_EOS:
      ok = pos == len;
      break;
    case ZX_REGEX_OP_WORD_START:
    case ZX_REGEX_OP_WORD_END:
    case ZX_REGEX_OP_WORD_BOUNDARY:
    case ZX_REGEX_OP_NON_WORD_BOUNDARY: {
      int left = pos > 0 && zx_regex_is_word_char((unsigned char)str[pos - 1]);
      int right = pos < len && zx_regex_is_word_char((unsigned char)str[pos]);
      if (n->op == ZX_REGEX_OP_WORD_START || n->op == ZX_REGEX_OP_WORD_END) {
        ok = left != right && right == (n->op == ZX_REGEX_OP_WORD_START);
      } else {
        ok = (left != right) == (n->op == ZX_REGEX_OP_WORD_BOUNDARY);
      }
      break;
    }
    case ZX_REGEX_OP_BACKREF: {
      int g = n->group;
      if (g > p->group_count) {
        ok = 0;
        break;
      }
      int start = st->start[g];
      int size = start < 0 ? -1 : st->end[g] - start;
      ok = size >= 0 && size <= limit - pos;
      for (int i = 0; ok && i < size; i++) {
        ok = zx_regex_equal((unsigned char)str[start + i], (unsigned char)str[pos + i],
                            p->flags);
      }
      if (ok) {
        pos += size;
      }
      break;
    }
    case ZX_REGEX_OP_GROUP_START:
    case ZX_REGEX_OP_GROUP_END:
    case ZX_REGEX_OP_SPLIT:
    case ZX_REGEX_OP_PROGRESS: {
      if (n->op == ZX_REGEX_OP_PROGRESS && zx_regex_reentered(stack, node, pos)) {
        ok = 0;
        break;
      }
      int old =
          n->op == ZX_REGEX_OP_GROUP_START ? st->start[n->group] : st->end[n->group];
      if (!zx_regex_push(stack, node, pos, old, st->last)) {
        st->error = ZX_REGEX_NO_MEMORY;
        return 0;
      }
      if (n->op == ZX_REGEX_OP_GROUP_START) {
        if (st->iterations[n->group]++ == 0) {
          st->first[n->group] = pos;
        }
        st->start[n->group] = pos;
      } else if (n->op == ZX_REGEX_OP_GROUP_END) {
        st->end[n->group] = pos;
        st->last = n->group;
      }
      break;
    }
    }
    node = ok ? n->out : zx_regex_backtrack(p, stack, st, &pos);
  }
  if (found) {
    best.steps = st->steps;
    *st = best;
  }
  return found;
}

static inline int zx_regex_execute(const ZxRegex *p, const char *str, int len, int pos,
                                   int fullmatch, ZxRegexMatch *st,
                                   ZxRegexStack *stack) {
  for (int i = 0; i <= p->group_count; i++) {
    st->iterations[i] = 0;
  }
  return zx_regex_execute_range(p, str, len, pos, fullmatch, st, stack, 0, 0, len);
}

/* Some callers need the captures from the last greedy iteration of an
   unbounded group. Its complete byte range is known only after matching the
   suffix. Walk the same subgraph within that range, preserving the original
   anchor boundaries and charging each pass to the same step budget. */
static inline int zx_regex_repeat_captures(const ZxRegex *p, const char *str, int len,
                                           int options, ZxRegexMatch *st,
                                           ZxRegexStack *stack) {
  for (int g = 1; g <= p->group_count; g++) {
    if (p->group_repeat[g] >= 0 || !st->iterations[g]) {
      continue;
    }
    int pos = st->first[g], limit = st->end[g];
    for (;;) {
      ZxRegexMatch part = *st;
      for (int i = g; i <= p->group_limit[g]; i++) {
        part.start[i] = part.end[i] = -1;
        part.iterations[i] = 0;
      }
      int found =
          zx_regex_execute_range(p, str, len, pos, 0, &part, stack, options, g, limit);
      st->steps = part.steps;
      if (part.error != ZX_REGEX_OK) {
        st->error = part.error;
        return 0;
      }
      if (!found) {
        break;
      }
      for (int i = g; i <= p->group_limit[g]; i++) {
        st->start[i] = part.start[i];
        st->end[i] = part.end[i];
        st->iterations[i] = part.iterations[i];
        if (part.iterations[i]) {
          st->first[i] = part.first[i];
        }
      }
      if (part.end[g] <= pos) {
        break;
      }
      pos = part.end[g];
    }
  }
  return 1;
}

/* Byte offsets are relative to str, including when starting in the middle.
   An anchored search tries only start_pos. A full match must end at len.
   On failure, error distinguishes no match from a resource limit. */
static inline int zx_regex_search_options(const ZxRegex *p, const char *str, size_t len,
                                          size_t start_pos, int anchored, int fullmatch,
                                          int options, ZxRegexMatch *st) {
  st->error = ZX_REGEX_OK;
  if (len > INT_MAX) {
    st->error = ZX_REGEX_TOO_COMPLEX;
    return 0;
  }
  if (start_pos > len) {
    return 0;
  }
  ZxRegexStack stack = {0};
  size_t max_start = anchored ? start_pos : len;
  int found = 0;
  for (size_t pos = start_pos; pos <= max_start; pos++) {
    for (int i = 0; i <= p->group_count; i++) {
      st->iterations[i] = 0;
      st->start[i] = -1;
      st->end[i] = -1;
    }
    st->steps = 0;
    st->last = 0;
    st->start[0] = (int)pos;
    found = zx_regex_execute_range(p, str, (int)len, (int)pos, fullmatch, st, &stack,
                                   options, 0, (int)len);
    if (found || st->error != ZX_REGEX_OK) {
      break;
    }
  }
  if (found && (options & ZX_REGEX_REPEAT_CAPTURES)) {
    found = zx_regex_repeat_captures(p, str, (int)len, options, st, &stack);
  }
  free(stack.frames);
  return found;
}

static inline int zx_regex_search(const ZxRegex *p, const char *str, size_t len,
                                  size_t start_pos, int anchored, int fullmatch,
                                  ZxRegexMatch *st) {
  return zx_regex_search_options(p, str, len, start_pos, anchored, fullmatch, 0, st);
}

#endif
