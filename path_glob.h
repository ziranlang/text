#ifndef ZIRAN_TEXT_PATH_GLOB_H
#define ZIRAN_TEXT_PATH_GLOB_H
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Path patterns as ripgrep and .gitignore files write them.
 *
 *   ?          one byte that is not a slash
 *   *          any bytes without a slash
 *   **         between slashes, at either end or alone: any folders
 *   [a-z]      one byte of a class, [!a-z] or [^a-z] one byte outside it
 *   {a,b}      one of the patterns, which may contain further braces
 *   \x         the character x itself
 *
 * A bracket that is never closed is an ordinary character. The pattern is UTF-8, paths
 * are bytes: a class with a character of several bytes contains each of its bytes. A
 * class can match a slash. Patterns match the whole path. Matching takes time in
 * proportion to the length of the path times the size of the pattern, whatever they
 * contain. */

enum {
  ZIRAN_GLOB_OK,
  ZIRAN_GLOB_MEMORY,
  ZIRAN_GLOB_ESCAPE,   /* Nothing follows the last backslash. */
  ZIRAN_GLOB_RANGE,    /* The end of a range comes before its start. */
  ZIRAN_GLOB_UNCLOSED, /* An opening brace without its closing one. */
  ZIRAN_GLOB_UNOPENED, /* A closing brace without its opening one. */
  ZIRAN_GLOB_NESTED,   /* More than ZIRAN_GLOB_DEPTH braces inside each other. */
  ZIRAN_GLOB_DEPTH = 200
};

/* One step of the automaton. SPLIT also continues at the step `other`. */
typedef struct {
  uint32_t kind, other;
} ZiranGlobStep;

typedef struct {
  ZiranGlobStep *steps;
  uint32_t (*classes)[8];
  size_t count, class_count;
  char *tail; /* Every match ends with these bytes. */
  size_t tail_length;
} ZiranGlob;

static inline const char *ziran_glob_error(int error) {
  static const char *const names[] = {"",
                                      "out of memory",
                                      "dangling '\\'",
                                      "invalid range; the start is after the end",
                                      "unclosed alternate group; missing '}'",
                                      "unopened alternate group; missing '{'",
                                      "too many nested alternate groups"};
  return error >= 0 && error <= ZIRAN_GLOB_NESTED ? names[error] : "unknown error";
}

/* Steps below 256 take that byte. */
enum {
  ZIRAN_GLOB_NAME = 256, /* Any byte except a slash. */
  ZIRAN_GLOB_ANY,
  ZIRAN_GLOB_CLASS, /* `other` is its number. */
  ZIRAN_GLOB_SPLIT,
  ZIRAN_GLOB_JUMP,
  ZIRAN_GLOB_END
};

/* A parsed part of the pattern. Parts of one branch form a list. */
enum {
  ZIRAN_GLOB_PART_TEXT, /* `a` bytes of the pattern from `b` on. */
  ZIRAN_GLOB_PART_ONE,
  ZIRAN_GLOB_PART_STAR,
  ZIRAN_GLOB_PART_FIRST, /* Folders at the start. */
  ZIRAN_GLOB_PART_LAST,  /* Everything below a folder. */
  ZIRAN_GLOB_PART_MIDDLE,
  ZIRAN_GLOB_PART_CLASS, /* `a` is its number. */
  ZIRAN_GLOB_PART_GROUP  /* `a` is its first branch. */
};

typedef struct {
  uint32_t kind, a, b;
  uint32_t before, next; /* Zero for none. */
} ZiranGlobPart;

typedef struct {
  uint32_t first, last, next, outer; /* outer: the branch that contains the group. */
} ZiranGlobBranch;

typedef struct {
  const unsigned char *text;
  size_t size, at, step;
  int unclosed; /* A bracket without an end was seen: none after it has one either. */
  int previous, current; /* Bytes of ASCII characters, 128 for others, -1 for none. */
  ZiranGlobPart *parts;
  ZiranGlobBranch *branches;
  uint32_t part_count, branch_count, branch, depth;
  ZiranGlob *out;
} ZiranGlobParser;

static inline size_t ziran_glob_width(unsigned char first) {
  return first < 0xc0 ? 1 : first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
}

/* Takes the next character. Returns its start, or NULL at the end. */
static inline const unsigned char *ziran_glob_take(ZiranGlobParser *p, size_t *width) {
  p->previous = p->current;
  if (p->at >= p->size) {
    p->current = -1;
    return NULL;
  }
  const unsigned char *start = p->text + p->at;
  size_t left = p->size - p->at;
  *width = ziran_glob_width(*start);
  if (*width > left) {
    *width = left;
  }
  p->at += *width;
  p->current = *start < 128 ? *start : 128;
  return start;
}

static inline int ziran_glob_peek(const ZiranGlobParser *p) {
  return p->at < p->size ? p->text[p->at] : -1;
}

static inline void ziran_glob_part(ZiranGlobParser *p, uint32_t kind, uint32_t a,
                                   uint32_t b) {
  ZiranGlobBranch *branch = &p->branches[p->branch];
  uint32_t added = ++p->part_count;
  p->parts[added] = (ZiranGlobPart){kind, a, b, branch->last, 0};
  if (branch->last) {
    p->parts[branch->last].next = added;
  } else {
    branch->first = added;
  }
  branch->last = added;
}

static inline uint32_t ziran_glob_branch(ZiranGlobParser *p, uint32_t outer) {
  uint32_t added = ++p->branch_count;
  p->branches[added] = (ZiranGlobBranch){0, 0, 0, outer};
  return added;
}

static inline void ziran_glob_stars(ZiranGlobParser *p) {
  ZiranGlobBranch *branch = &p->branches[p->branch];
  int before = p->previous, after;
  size_t width;
  if (ziran_glob_peek(p) != '*') {
    ziran_glob_part(p, ZIRAN_GLOB_PART_STAR, 0, 0);
    return;
  }
  ziran_glob_take(p, &width);
  after = ziran_glob_peek(p);
  if (!branch->last) {
    if (after == -1 || after == '/') {
      ziran_glob_part(p, ZIRAN_GLOB_PART_FIRST, 0, 0);
      ziran_glob_take(p, &width);
    } else {
      ziran_glob_part(p, ZIRAN_GLOB_PART_STAR, 0, 0);
    }
    return;
  }
  int inside = p->depth > 0;
  int ends = after == -1 || (inside && (after == ',' || after == '}'));
  if ((before != '/' && !(inside && (before == ',' || before == '{'))) ||
      (!ends && after != '/')) {
    ziran_glob_part(p, ZIRAN_GLOB_PART_STAR, 0, 0);
    return;
  }
  if (after == '/' || after == -1) {
    ziran_glob_take(p, &width);
  }
  /* The stars include the slash in front of them. */
  ZiranGlobPart *last = &p->parts[branch->last];
  if (last->kind == ZIRAN_GLOB_PART_FIRST || last->kind == ZIRAN_GLOB_PART_LAST) {
    return;
  }
  last->kind = ends ? ZIRAN_GLOB_PART_LAST : ZIRAN_GLOB_PART_MIDDLE;
}

static inline int ziran_glob_add_range(uint32_t *set, unsigned low, unsigned high) {
  for (unsigned byte = low; byte <= high; byte++) {
    set[byte / 32] |= (uint32_t)1 << byte % 32;
  }
  return low <= high;
}

/* Characters of a class, from `low` to `high`. */
typedef struct {
  const unsigned char *low, *high;
  size_t low_width, high_width;
} ZiranGlobRange;

/* Only the last byte of the start and the first byte of the end make a range. */
static inline int ziran_glob_add(uint32_t *set, const ZiranGlobRange *range) {
  size_t last = range->low_width;
  if (range->low_width == range->high_width &&
      !memcmp(range->low, range->high, range->low_width)) {
    last = 0;
  }
  for (size_t i = 0; i < range->low_width; i++) {
    ziran_glob_add_range(set, range->low[i], range->low[i]);
  }
  for (size_t i = 0; last && i < range->high_width; i++) {
    ziran_glob_add_range(set, range->high[i], range->high[i]);
  }
  return !last || ziran_glob_add_range(set, range->low[last - 1], range->high[0]);
}

/* Returns an error, or -1 when the bracket is never closed. */
static inline int ziran_glob_class(ZiranGlobParser *p) {
  uint32_t *set = p->out->classes[p->out->class_count];
  ZiranGlobRange now = {0};
  const unsigned char *c;
  size_t width;
  int negated = 0, first = 1, range = 0, valid = 1;
  memset(set, 0, sizeof *p->out->classes);
  if (ziran_glob_peek(p) == '!' || ziran_glob_peek(p) == '^') {
    ziran_glob_take(p, &width);
    negated = 1;
  }
  for (;; first = 0) {
    if (!(c = ziran_glob_take(p, &width))) {
      return -1;
    }
    if (*c == ']' && !first) {
      break;
    }
    if (*c == '-' && !first && !range) {
      range = 1;
      continue;
    }
    if (range) {
      size_t shared = now.low_width < width ? now.low_width : width;
      if (memcmp(now.low, c, shared) > 0) {
        return ZIRAN_GLOB_RANGE;
      }
      range = 0;
    } else {
      valid &= first || ziran_glob_add(set, &now);
      now.low = c;
      now.low_width = width;
    }
    now.high = c;
    now.high_width = width;
  }
  valid &= ziran_glob_add(set, &now);
  if (!valid) {
    return ZIRAN_GLOB_RANGE;
  }
  if (range) {
    ziran_glob_add_range(set, '-', '-');
  }
  for (size_t i = 0; negated && i < 8; i++) {
    set[i] = ~set[i];
  }
  ziran_glob_part(p, ZIRAN_GLOB_PART_CLASS, (uint32_t)p->out->class_count++, 0);
  return ZIRAN_GLOB_OK;
}

static inline int ziran_glob_parse(ZiranGlobParser *p) {
  const unsigned char *c;
  size_t width;
  uint32_t groups[ZIRAN_GLOB_DEPTH];
  while ((c = ziran_glob_take(p, &width))) {
    if (*c == '?') {
      ziran_glob_part(p, ZIRAN_GLOB_PART_ONE, 0, 0);
    } else if (*c == '*') {
      ziran_glob_stars(p);
    } else if (*c == '[' && !p->unclosed) {
      size_t at = p->at;
      int previous = p->previous, current = p->current, error = ziran_glob_class(p);
      if (error > 0) {
        return error;
      }
      if (error) {
        p->at = at;
        p->previous = previous;
        p->current = current;
        p->unclosed = 1;
        ziran_glob_part(p, ZIRAN_GLOB_PART_TEXT, 1, (uint32_t)(at - 1));
      }
    } else if (*c == '{') {
      if (p->depth == ZIRAN_GLOB_DEPTH) {
        return ZIRAN_GLOB_NESTED;
      }
      uint32_t first = ziran_glob_branch(p, p->branch);
      groups[p->depth++] = first;
      p->branch = first;
    } else if (*c == '}') {
      if (!p->depth) {
        return ZIRAN_GLOB_UNOPENED;
      }
      uint32_t first = groups[--p->depth];
      p->branch = p->branches[first].outer;
      ziran_glob_part(p, ZIRAN_GLOB_PART_GROUP, first, 0);
    } else if (*c == ',' && p->depth) {
      uint32_t next = ziran_glob_branch(p, p->branches[p->branch].outer);
      p->branches[p->branch].next = next;
      p->branch = next;
    } else {
      if (*c == '\\' && !(c = ziran_glob_take(p, &width))) {
        return ZIRAN_GLOB_ESCAPE;
      }
      ziran_glob_part(p, ZIRAN_GLOB_PART_TEXT, (uint32_t)width,
                      (uint32_t)(c - p->text));
    }
  }
  return p->depth ? ZIRAN_GLOB_UNCLOSED : ZIRAN_GLOB_OK;
}

static inline size_t ziran_glob_step(ZiranGlobParser *p, uint32_t kind, size_t other) {
  p->out->steps[p->step] = (ZiranGlobStep){kind, (uint32_t)other};
  return p->step++;
}

/* `kind` any number of times. */
static inline void ziran_glob_repeat(ZiranGlobParser *p, uint32_t kind) {
  size_t start = ziran_glob_step(p, ZIRAN_GLOB_SPLIT, 0);
  ziran_glob_step(p, kind, 0);
  ziran_glob_step(p, ZIRAN_GLOB_JUMP, start);
  p->out->steps[start].other = (uint32_t)p->step;
}

/* Optionally folders, each with its slash. */
static inline void ziran_glob_folders(ZiranGlobParser *p) {
  size_t start = ziran_glob_step(p, ZIRAN_GLOB_SPLIT, 0);
  ziran_glob_repeat(p, ZIRAN_GLOB_ANY);
  ziran_glob_step(p, '/', 0);
  p->out->steps[start].other = (uint32_t)p->step;
}

/* A branch that matches only the empty path. Groups leave these out. */
static inline int ziran_glob_empty(const ZiranGlobParser *p, uint32_t branch) {
  for (uint32_t i = p->branches[branch].first; i; i = p->parts[i].next) {
    if (p->parts[i].kind != ZIRAN_GLOB_PART_GROUP) {
      return 0;
    }
    for (uint32_t b = p->parts[i].a; b; b = p->branches[b].next) {
      if (!ziran_glob_empty(p, b)) {
        return 0;
      }
    }
  }
  return 1;
}

static inline void ziran_glob_emit(ZiranGlobParser *p, uint32_t branch) {
  for (uint32_t i = p->branches[branch].first; i; i = p->parts[i].next) {
    const ZiranGlobPart *part = &p->parts[i];
    switch (part->kind) {
    case ZIRAN_GLOB_PART_TEXT:
      for (uint32_t k = 0; k < part->a; k++) {
        ziran_glob_step(p, p->text[part->b + k], 0);
      }
      break;
    case ZIRAN_GLOB_PART_ONE:
      ziran_glob_step(p, ZIRAN_GLOB_NAME, 0);
      break;
    case ZIRAN_GLOB_PART_STAR:
      ziran_glob_repeat(p, ZIRAN_GLOB_NAME);
      break;
    case ZIRAN_GLOB_PART_FIRST:
      ziran_glob_folders(p);
      break;
    case ZIRAN_GLOB_PART_LAST:
      ziran_glob_step(p, '/', 0);
      ziran_glob_repeat(p, ZIRAN_GLOB_ANY);
      break;
    case ZIRAN_GLOB_PART_MIDDLE:
      ziran_glob_step(p, '/', 0);
      ziran_glob_folders(p);
      break;
    case ZIRAN_GLOB_PART_CLASS:
      ziran_glob_step(p, ZIRAN_GLOB_CLASS, part->a);
      break;
    default: {
      /* Jumps to the end form a list through `other` until the end is known. */
      size_t ends = SIZE_MAX, waiting = SIZE_MAX;
      for (uint32_t b = part->a; b; b = p->branches[b].next) {
        if (ziran_glob_empty(p, b)) {
          continue;
        }
        if (waiting != SIZE_MAX) {
          ends = ziran_glob_step(p, ZIRAN_GLOB_JUMP, ends);
          p->out->steps[waiting].other = (uint32_t)p->step;
        }
        waiting = ziran_glob_step(p, ZIRAN_GLOB_SPLIT, 0);
        ziran_glob_emit(p, b);
      }
      if (waiting != SIZE_MAX) {
        /* The last branch is the only way on. */
        p->out->steps[waiting] =
            (ZiranGlobStep){ZIRAN_GLOB_JUMP, (uint32_t)waiting + 1};
      }
      while (ends != SIZE_MAX) {
        uint32_t next = p->out->steps[ends].other;
        p->out->steps[ends].other = (uint32_t)p->step;
        ends = next == UINT32_MAX ? SIZE_MAX : next;
      }
    }
    }
  }
}

static inline void ziran_glob_free(ZiranGlob *glob) {
  free(glob->steps);
  free(glob->classes);
  free(glob->tail);
  memset(glob, 0, sizeof *glob);
}

/* Returns ZIRAN_GLOB_OK or an error, after which there is nothing to free. */
static inline int ziran_glob_compile(const char *pattern, size_t size, ZiranGlob *out) {
  memset(out, 0, sizeof *out);
  if (size > UINT32_MAX / 64) {
    return ZIRAN_GLOB_MEMORY;
  }
  size_t brackets = 1;
  for (size_t i = 0; i < size; i++) {
    brackets += pattern[i] == '[';
  }
  ZiranGlobParser p = {.text = (const unsigned char *)pattern,
                       .size = size,
                       .previous = -1,
                       .current = -1,
                       .out = out};
  /* Every character makes at most one part and one branch, and six steps. */
  p.parts = malloc((size + 2) * sizeof *p.parts);
  p.branches = malloc((size + 3) * sizeof *p.branches);
  out->steps = malloc((size * 6 + 8) * sizeof *out->steps);
  out->classes = malloc(brackets * sizeof *out->classes);
  out->tail = malloc(size + 1);
  int error = ZIRAN_GLOB_MEMORY;
  if (p.parts && p.branches && out->steps && out->classes && out->tail) {
    p.branch = ziran_glob_branch(&p, 0);
    error = ziran_glob_parse(&p);
  }
  if (!error) {
    uint32_t first = p.branches[1].first;
    if (first && !p.parts[first].next && p.parts[first].kind == ZIRAN_GLOB_PART_FIRST) {
      ziran_glob_repeat(&p, ZIRAN_GLOB_ANY); /* Two stars alone. */
    } else {
      ziran_glob_emit(&p, 1);
    }
    ziran_glob_step(&p, ZIRAN_GLOB_END, 0);
    out->count = p.step;
    uint32_t last = p.branches[1].last;
    while (last && p.parts[last].kind == ZIRAN_GLOB_PART_TEXT) {
      out->tail_length += p.parts[last].a;
      last = p.parts[last].before;
    }
    size_t at = 0;
    for (last = last ? p.parts[last].next : first; last; last = p.parts[last].next) {
      memcpy(out->tail + at, pattern + p.parts[last].b, p.parts[last].a);
      at += p.parts[last].a;
    }
  }
  free(p.parts);
  free(p.branches);
  if (error) {
    ziran_glob_free(out);
  }
  return error;
}

/* The number of words that a match needs to work in. */
static inline size_t ziran_glob_room(const ZiranGlob *glob) {
  return glob->count * 4;
}

/* Adds a step and all that follow without taking a byte. `mark` holds the last byte
 * position, counted from one, at which a step was added. Returns the new count. */
static inline size_t ziran_glob_follow(const ZiranGlob *glob, uint32_t *list,
                                       size_t count, uint32_t *mark, uint32_t *stack,
                                       uint32_t at, uint32_t step) {
  size_t top = 0;
  stack[top++] = step;
  while (top) {
    step = stack[--top];
    while (mark[step] != at) {
      mark[step] = at;
      const ZiranGlobStep *s = &glob->steps[step];
      if (s->kind == ZIRAN_GLOB_JUMP) {
        step = s->other;
      } else if (s->kind == ZIRAN_GLOB_SPLIT) {
        if (mark[s->other] != at) {
          stack[top++] = s->other;
        }
        step++;
      } else {
        list[count++] = step;
      }
    }
  }
  return count;
}

/* Whether the pattern matches the whole path. `room` holds ziran_glob_room words of any
 * content, which only one thread may use at a time. Paths are shorter than 4 GiB. */
static inline int ziran_glob_match(const ZiranGlob *glob, uint32_t *room,
                                   const char *path, size_t size) {
  if (size < glob->tail_length || size >= UINT32_MAX - 1 ||
      (glob->tail_length &&
       memcmp(path + size - glob->tail_length, glob->tail, glob->tail_length))) {
    return 0;
  }
  uint32_t *now = room, *next = now + glob->count, *mark = next + glob->count,
           *stack = mark + glob->count;
  memset(mark, 0, glob->count * sizeof *mark);
  size_t count = ziran_glob_follow(glob, now, 0, mark, stack, 1, 0);
  for (size_t i = 0; i < size && count; i++) {
    unsigned char byte = (unsigned char)path[i];
    size_t found = 0;
    for (size_t k = 0; k < count; k++) {
      const ZiranGlobStep *s = &glob->steps[now[k]];
      if (s->kind == byte || s->kind == ZIRAN_GLOB_ANY ||
          (s->kind == ZIRAN_GLOB_NAME && byte != '/') ||
          (s->kind == ZIRAN_GLOB_CLASS &&
           (glob->classes[s->other][byte / 32] >> byte % 32 & 1))) {
        found = ziran_glob_follow(glob, next, found, mark, stack, (uint32_t)i + 2,
                                  now[k] + 1);
      }
    }
    uint32_t *swap = now;
    now = next;
    next = swap;
    count = found;
  }
  for (size_t k = 0; k < count; k++) {
    if (glob->steps[now[k]].kind == ZIRAN_GLOB_END) {
      return 1;
    }
  }
  return 0;
}
#endif
