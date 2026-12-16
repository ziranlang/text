/* Allocation-free C99 Markdown syntax ranges, extracted from text's scanners.
 * See MARKED-LICENSE.txt for the Marked-derived recognition rules.
 * Offsets use the reader's units; the core does not assume UTF-8 or UTF-16. */
#ifndef ZIRAN_MARKDOWN_FORMAT_H
#define ZIRAN_MARKDOWN_FORMAT_H
#include <stddef.h>
#include <stdbool.h>

typedef struct {
  const void *context;
  size_t length;
  unsigned (*read)(const void *context, size_t offset);
} ZxMarkdownSource;

typedef struct {
  size_t start, end;
} ZxMarkdownRange;

typedef struct {
  ZxMarkdownRange marker;
  unsigned character, number;
  bool ordered;
} ZxMarkdownMarker;

typedef struct {
  ZxMarkdownRange raw, content;
} ZxMarkdownCode;

static unsigned zx_md_at(const ZxMarkdownSource *s, size_t i) {
  return i < s->length ? s->read(s->context, i) : 0;
}

static bool zx_md_blank(unsigned c) {
  return c == ' ' || c == '\t';
}

static size_t zx_md_run(const ZxMarkdownSource *s, size_t i, size_t end, unsigned c) {
  while (i < end && zx_md_at(s, i) == c) {
    i++;
  }
  return i;
}

/* Caller owns indentation, paragraph interruption and dialect policy. */
static bool zx_md_heading(const ZxMarkdownSource *s, size_t start, size_t end,
                          bool allow_unseparated, ZxMarkdownMarker *out) {
  size_t after = zx_md_run(s, start, end, '#');
  if (after == start || after - start > 6 ||
      !(after == end || zx_md_blank(zx_md_at(s, after)) || allow_unseparated)) {
    return false;
  }
  *out = (ZxMarkdownMarker){{start, after}, '#', (unsigned)(after - start), false};
  return true;
}

static size_t zx_md_heading_content_end(const ZxMarkdownSource *s, size_t start,
                                        size_t end) {
  size_t tail = end;
  while (tail > start && zx_md_blank(zx_md_at(s, tail - 1))) {
    tail--;
  }
  size_t after = tail;
  while (tail > start && zx_md_at(s, tail - 1) == '#') {
    tail--;
  }
  if (tail == after || (tail > start && !zx_md_blank(zx_md_at(s, tail - 1)))) {
    return end;
  }
  while (tail > start && zx_md_blank(zx_md_at(s, tail - 1))) {
    tail--;
  }
  return tail;
}

static bool zx_md_rule(const ZxMarkdownSource *s, size_t start, size_t end,
                       ZxMarkdownMarker *out) {
  unsigned c = zx_md_at(s, start), count = 0;
  size_t last = start;
  if (c != '-' && c != '_' && c != '*') {
    return false;
  }
  for (size_t i = start; i < end; i++) {
    if (zx_md_at(s, i) == c) {
      count++;
      last = i + 1;
    } else if (!zx_md_blank(zx_md_at(s, i))) {
      return false;
    }
  }
  if (count < 3) {
    return false;
  }
  *out = (ZxMarkdownMarker){{start, last}, c, count, false};
  return true;
}

static bool zx_md_fence(const ZxMarkdownSource *s, size_t start, size_t end,
                        bool opening, ZxMarkdownMarker *out) {
  unsigned c = zx_md_at(s, start);
  if (c != '`' && c != '~') {
    return false;
  }
  size_t after = zx_md_run(s, start, end, c);
  if (after - start < 3) {
    return false;
  }
  if (opening && c == '`') {
    for (size_t i = after; i < end; i++) {
      if (zx_md_at(s, i) == '`') {
        return false;
      }
    }
  }
  *out = (ZxMarkdownMarker){{start, after}, c, (unsigned)(after - start), false};
  return true;
}

static bool zx_md_list_marker(const ZxMarkdownSource *s, size_t start, size_t end,
                              ZxMarkdownMarker *out) {
  size_t i = start;
  unsigned c = zx_md_at(s, i), number = 0;
  bool ordered = c >= '0' && c <= '9';
  if (ordered) {
    while (i < end && zx_md_at(s, i) >= '0' && zx_md_at(s, i) <= '9') {
      if (i - start == 9) {
        return false;
      }
      number = number * 10 + zx_md_at(s, i++) - '0';
    }
    c = zx_md_at(s, i);
    if (c != '.' && c != ')') {
      return false;
    }
  } else if (c != '-' && c != '+' && c != '*') {
    return false;
  }
  i++;
  if (i > end || (i < end && !zx_md_blank(zx_md_at(s, i)))) {
    return false;
  }
  *out = (ZxMarkdownMarker){{start, i}, c, number, ordered};
  return true;
}

/* Equal-width backtick runs. Consumers normalize content after parsing. */
static bool zx_md_code(const ZxMarkdownSource *s, size_t start, size_t end,
                       ZxMarkdownCode *out) {
  if (start >= end || zx_md_at(s, start) != '`') {
    return false;
  }
  size_t first = zx_md_run(s, start, end, '`');
  for (size_t i = first; i < end;) {
    if (zx_md_at(s, i) != '`') {
      i++;
      continue;
    }
    size_t after = zx_md_run(s, i, end, '`');
    if (after - i == first - start) {
      *out = (ZxMarkdownCode){{start, after}, {first, i}};
      return true;
    }
    i = after;
  }
  return false;
}
#endif
