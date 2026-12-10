#include "zx/runtime.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#define MAX_RUNS 64
#define MAX_LINKS 16

typedef struct {
  const uint16_t *text;
  size_t length;
} Source;

enum { PLAIN, STRONG, EMPHASIS, CODE, LINK, STRONG_EMPHASIS };

enum { PARAGRAPH, HEADING, QUOTE, BULLET, ORDERED, CODE_BLOCK, RULE, BLANK };

enum { CODE_TOKEN, LINK_TOKEN, IMAGE_TOKEN };

typedef struct {
  ZxRuntime *runtime;
  ZxValue styles[6], kinds[8], span_keys[3], line_keys[5], cursor_keys[4], step_keys[2];
} Markdown;

typedef struct {
  size_t start, end, available, opening, closing;
  long strong_opened, strong_closed, emphasis_opened, emphasis_closed;
  unsigned marker;
  bool can_open, can_close;
} Delimiter;

typedef struct {
  size_t start, end, from, to;
  int kind;
} Token;

typedef struct {
  size_t offset;
  unsigned fence;
  double width, indent;
  ZxValue fence_value;
  bool done;
} Cursor;

static void names(ZxRuntime *r, ZxValue *values, const char *const *list,
                  size_t count) {
  for (size_t at = 0; at < count; at++) {
    values[at] = zx_utf8(r, list[at]);
  }
}

static Markdown markdown(ZxRuntime *r) {
  Markdown m = {.runtime = r};
  names(r, m.styles,
        (const char *const[]){"plain", "strong", "emphasis", "code", "link",
                              "strong-emphasis"},
        6);
  names(r, m.kinds,
        (const char *const[]){"paragraph", "heading", "quote", "bullet", "ordered",
                              "code", "rule", "blank"},
        8);
  names(r, m.span_keys, (const char *const[]){"text", "style", "image"}, 3);
  names(r, m.line_keys,
        (const char *const[]){"text", "kind", "level", "marker", "spans"}, 5);
  names(r, m.cursor_keys, (const char *const[]){"offset", "fence", "width", "indent"},
        4);
  names(r, m.step_keys, (const char *const[]){"line", "next"}, 2);
  return m;
}

static Source source(ZxValue value) {
  if (value.type != ZX_STRING) {
    zx_error("Markdown requires text");
  }
  return (Source){value.heap->text, value.heap->length};
}

static ZxValue slice(Markdown *m, Source s, size_t start, size_t end) {
  return zx_string(m->runtime, s.text + start, end > start ? end - start : 0);
}

static unsigned at_code(Source s, size_t at) {
  return at < s.length ? s.text[at] : 0;
}

static bool blank(unsigned code) {
  return code == ' ' || code == '\t';
}

static bool punctuation(unsigned code) {
  return (code >= 33 && code <= 47) || (code >= 58 && code <= 64) ||
         (code >= 91 && code <= 96) || (code >= 123 && code <= 126);
}

static bool escaped(Source s, size_t at, size_t end) {
  return s.text[at] == '\\' && at + 1 < end && punctuation(s.text[at + 1]);
}

static size_t skip_blanks(Source s, size_t at, size_t end) {
  while (at < end && blank(s.text[at])) {
    at++;
  }
  return at;
}

static size_t run_end(Source s, size_t at, size_t end, unsigned marker) {
  while (at < end && s.text[at] == marker) {
    at++;
  }
  return at;
}

static ZxValue unescape(Markdown *m, Source s, size_t start, size_t end) {
  size_t at = start;
  while (at < end && !escaped(s, at, end)) {
    at++;
  }
  if (at == end) {
    return slice(m, s, start, end);
  }
  ZxValue result = slice(m, s, start, end);
  size_t used = at - start;
  while (at < end) {
    if (escaped(s, at, end)) {
      at++;
    }
    result.heap->text[used++] = s.text[at++];
  }
  result.heap->text[used] = 0;
  result.heap->length = used;
  return result;
}

static Delimiter delimiter(Source s, size_t start, size_t end, size_t from, size_t to) {
  unsigned marker = s.text[start];
  bool before_space = start == from || blank(s.text[start - 1]);
  bool after_space = end == to || blank(s.text[end]);
  bool before_punctuation = !before_space && punctuation(s.text[start - 1]);
  bool after_punctuation = !after_space && punctuation(s.text[end]);
  bool left =
      !after_space && (!after_punctuation || before_space || before_punctuation);
  bool right =
      !before_space && (!before_punctuation || after_space || after_punctuation);
  return (Delimiter){
      .start = start,
      .end = end,
      .available = end - start,
      .marker = marker,
      .can_open = left && (marker == '*' || !right || before_punctuation),
      .can_close = right && (marker == '*' || !left || after_punctuation)};
}

static void pair_delimiters(Delimiter *runs, size_t count) {
  for (size_t at = 0; at < count; at++) {
    Delimiter *closer = &runs[at];
    if (!closer->can_close) {
      continue;
    }
    for (size_t prior = at; closer->available && prior > 0;) {
      Delimiter *opener = &runs[--prior];
      size_t open_length = opener->end - opener->start;
      size_t close_length = closer->end - closer->start;
      bool blocked = (opener->can_close || closer->can_open) &&
                     (open_length + close_length) % 3 == 0 && open_length % 3 != 0;
      if (!opener->can_open || !opener->available || opener->marker != closer->marker ||
          blocked) {
        continue;
      }
      for (size_t between = prior + 1; between < at; between++) {
        runs[between].can_open = false;
      }
      size_t matched =
          opener->available < closer->available ? opener->available : closer->available;
      opener->available -= matched;
      closer->available -= matched;
      opener->opening += matched;
      closer->closing += matched;
      opener->strong_opened += (long)(matched / 2);
      closer->strong_closed += (long)(matched / 2);
      opener->emphasis_opened += (long)(matched % 2);
      closer->emphasis_closed += (long)(matched % 2);
    }
  }
}

static bool link_at(Source s, size_t start, size_t end, Token *token) {
  bool image = s.text[start] == '!';
  size_t from = start + (image ? 2 : 1), to = from;
  while (to < end && s.text[to] != ']' && s.text[to] != '[') {
    to += escaped(s, to, end) ? 2 : 1;
  }
  if (at_code(s, to) != ']' || to + 1 >= end || s.text[to + 1] != '(') {
    return false;
  }
  size_t close = to + 2;
  while (close < end && s.text[close] != ')' && !blank(s.text[close])) {
    close++;
  }
  if (close >= end || close == to + 2 || s.text[close] != ')') {
    return false;
  }
  *token = (Token){start, close + 1, from, to, image ? IMAGE_TOKEN : LINK_TOKEN};
  return true;
}

static bool code_at(Source s, size_t start, size_t from, size_t end, Token *token) {
  for (size_t at = from; at < end;) {
    if (s.text[at] != '`') {
      at++;
      continue;
    }
    size_t close = run_end(s, at, end, '`');
    if (close - at == from - start) {
      *token = (Token){start, close, from, at, CODE_TOKEN};
      return true;
    }
    at = close;
  }
  return false;
}

static void push(Markdown *m, ZxValue array, ZxValue value) {
  zx_set(m->runtime, array, zx_number((double)array.heap->length), value);
}

static void span(Markdown *m, ZxValue spans, ZxValue text, int style, bool image) {
  ZxValue items[] = {text, m->styles[style], zx_boolean(true)};
  push(m, spans, zx_object(m->runtime, m->span_keys, items, image ? 3 : 2));
}

static int styled(long strong, long emphasis, int base) {
  if (strong > 0) {
    return emphasis > 0 ? STRONG_EMPHASIS : STRONG;
  }
  return emphasis > 0 ? EMPHASIS : base;
}

static void inline_spans(Markdown *m, ZxValue spans, Source s, size_t from, size_t to,
                         int base, long strong, long emphasis, bool allow_links) {
  Delimiter runs[MAX_RUNS];
  Token tokens[MAX_RUNS + MAX_LINKS];
  size_t run_count = 0, token_count = 0, links = 0, link_attempts = 0,
         code_attempts = 0;
  for (size_t at = from; at < to;) {
    if (escaped(s, at, to)) {
      at += 2;
      continue;
    }
    unsigned marker = s.text[at];
    size_t end = at + 1;
    bool found = false;
    Token token;
    if (marker == '`') {
      end = run_end(s, at, to, marker);
      if (code_attempts < MAX_RUNS) {
        code_attempts++;
        found = code_at(s, at, end, to, &token);
      }
    } else if (allow_links && links < MAX_LINKS && link_attempts < MAX_RUNS &&
               (marker == '[' || (marker == '!' && at_code(s, at + 1) == '['))) {
      link_attempts++;
      found = link_at(s, at, to, &token);
      links += found;
    } else if (marker == '*' || marker == '_') {
      end = run_end(s, at, to, marker);
      if (run_count == MAX_RUNS) {
        span(m, spans, slice(m, s, from, to), styled(strong, emphasis, base), false);
        return;
      }
      runs[run_count++] = delimiter(s, at, end, from, to);
    }
    if (found) {
      tokens[token_count++] = token;
      end = token.end;
    }
    at = end;
  }
  pair_delimiters(runs, run_count);
  size_t start = from, run_index = 0, token_index = 0;
  while (run_index < run_count || token_index < token_count) {
    bool next_run =
        run_index < run_count && (token_index == token_count ||
                                  runs[run_index].start < tokens[token_index].start);
    if (next_run && !runs[run_index].opening && !runs[run_index].closing) {
      run_index++;
      continue;
    }
    size_t end = next_run ? runs[run_index].start : tokens[token_index].start;
    int style = styled(strong, emphasis, base);
    if (start < end) {
      span(m, spans, unescape(m, s, start, end), style, false);
    }
    if (next_run) {
      Delimiter run = runs[run_index++];
      strong -= run.strong_closed;
      emphasis -= run.emphasis_closed;
      if (run.available) {
        span(m, spans, slice(m, s, run.start + run.closing, run.end - run.opening),
             styled(strong, emphasis, base), false);
      }
      strong += run.strong_opened;
      emphasis += run.emphasis_opened;
      start = run.end;
    } else {
      Token token = tokens[token_index++];
      if (token.kind == LINK_TOKEN) {
        inline_spans(m, spans, s, token.from, token.to, LINK, strong, emphasis, false);
      } else if (token.kind == IMAGE_TOKEN) {
        span(m, spans, slice(m, s, token.start, token.end), style, true);
      } else {
        span(m, spans, slice(m, s, token.from, token.to), CODE, false);
      }
      start = token.end;
    }
  }
  if (start < to) {
    span(m, spans, unescape(m, s, start, to), styled(strong, emphasis, base), false);
  }
}

static size_t heading_end(Source s, size_t start, size_t end) {
  size_t tail = end;
  while (tail > start && blank(s.text[tail - 1])) {
    tail--;
  }
  size_t after = tail;
  while (tail > start && s.text[tail - 1] == '#') {
    tail--;
  }
  if (tail == after || (tail > start && !blank(s.text[tail - 1]))) {
    return end;
  }
  while (tail > start && blank(s.text[tail - 1])) {
    tail--;
  }
  return tail;
}

static size_t rule_end(Source s, size_t from, size_t end, unsigned marker) {
  size_t count = 0, last = from;
  for (size_t at = from; at < end; at++) {
    if (s.text[at] == marker) {
      count++;
      last = at + 1;
    } else if (!blank(s.text[at])) {
      return from;
    }
  }
  return count >= 3 ? last : from;
}

static bool bullet(unsigned marker) {
  return marker == '-' || marker == '*' || marker == '+';
}

static size_t list_end(Source s, size_t from, size_t end) {
  size_t at = from + 1;
  if (!bullet(s.text[from])) {
    at = from;
    while (at < end && at - from < 10 && s.text[at] >= '0' && s.text[at] <= '9') {
      at++;
    }
    if (at == from || at - from > 9 ||
        (at_code(s, at) != '.' && at_code(s, at) != ')')) {
      return from;
    }
    at++;
  }
  return at == end || blank(at_code(s, at)) ? at : from;
}

static void preview(Markdown *m, Source s, size_t start, size_t end, ZxValue *parts) {
  size_t from = 0, to = end;
  unsigned first = s.text[start];
  if (first == '#') {
    size_t after = run_end(s, start, end, first);
    if (after - start <= 6 && (after == end || blank(s.text[after]))) {
      parts[1] = m->kinds[HEADING];
      parts[2] = zx_number((double)(after - start));
      parts[3] = slice(m, s, start, after);
      from = skip_blanks(s, after, end);
      to = heading_end(s, from, end);
    }
  } else if (first == '>') {
    parts[1] = m->kinds[QUOTE];
    parts[3] = slice(m, s, start, start + 1);
    from = start + 1;
    if (from < end && blank(s.text[from])) {
      from++;
    }
  } else {
    if (first == '-' || first == '*' || first == '_') {
      size_t after = rule_end(s, start, end, first);
      if (after != start) {
        parts[1] = m->kinds[RULE];
        parts[3] = slice(m, s, start, after);
        return;
      }
    }
    size_t after = list_end(s, start, end);
    if (after != start) {
      parts[1] = m->kinds[bullet(first) ? BULLET : ORDERED];
      parts[3] = slice(m, s, start, after);
      from = skip_blanks(s, after, end);
    }
  }
  inline_spans(m, parts[4], s, from, to, PLAIN, 0, 0, true);
}

static size_t offset(double value, size_t length) {
  value = isnan(value) ? 0 : trunc(value);
  if (value < 0) {
    value += (double)length;
  }
  return value <= 0 ? 0 : value >= (double)length ? length : (size_t)value;
}

static ZxValue read_line(Markdown *m, Source full, Cursor *cursor,
                         size_t start_offset) {
  size_t separator = cursor->offset;
  while (separator < full.length && full.text[separator] != '\n') {
    separator++;
  }
  cursor->done = separator == full.length;
  cursor->offset = cursor->done ? full.length : separator + 1;
  Source s = {full.text + start_offset,
              separator > start_offset ? separator - start_offset : 0};
  size_t end = s.length;
  if (!cursor->done && end && s.text[end - 1] == '\r') {
    end--;
  }
  ZxValue parts[] = {slice(m, s, 0, s.length), m->kinds[PARAGRAPH], zx_number(0),
                     slice(m, s, 0, 0), zx_array(m->runtime, NULL, 0)};
  size_t start = skip_blanks(s, 0, end);
  size_t spaces = run_end(s, 0, end, ' ');
  unsigned first = at_code(s, start);
  bool fence_start = start == spaces && start <= 3 && (first == '`' || first == '~');
  size_t after = fence_start ? run_end(s, start, end, first) : start;
  size_t count = after - start;
  bool backtick_suffix = false;
  if (first == '`' && count >= 3) {
    for (size_t i = after; i < end; i++) {
      if (s.text[i] == '`') {
        backtick_suffix = true;
        break;
      }
    }
  }
  if (cursor->fence_value.heap->length) {
    parts[1] = m->kinds[CODE_BLOCK];
    if (cursor->fence == first && (double)count >= cursor->width &&
        skip_blanks(s, after, end) == end) {
      parts[3] = slice(m, s, start, after);
      cursor->fence = 0;
      cursor->fence_value = slice(m, s, 0, 0);
    } else if (end > 0) {
      double indentation =
          isnan(cursor->indent) ? 0 : fmin(cursor->indent, (double)spaces);
      size_t content = offset(indentation, s.length);
      if (content < end) {
        span(m, parts[4], slice(m, s, content, end), CODE, false);
      }
    }
  } else if (count >= 3 && !backtick_suffix) {
    parts[1] = m->kinds[CODE_BLOCK];
    parts[3] = slice(m, s, start, after);
    cursor->fence = first;
    cursor->fence_value = slice(m, s, start, start + 1);
    cursor->width = (double)count;
    cursor->indent = (double)start;
  } else if (start == end) {
    parts[1] = m->kinds[BLANK];
  } else if (spaces >= 4 || at_code(s, spaces) == '\t') {
    parts[1] = m->kinds[CODE_BLOCK];
    size_t indentation = spaces >= 4 ? 4 : spaces + 1;
    span(m, parts[4], slice(m, s, indentation, end), CODE, false);
  } else {
    preview(m, s, start, end, parts);
  }
  return zx_object(m->runtime, m->line_keys, parts, 5);
}

static ZxValue lines(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  Source input = source(count ? args[0] : zx_void());
  Markdown m = markdown(r);
  Cursor cursor = {.fence_value = slice(&m, input, 0, 0)};
  ZxValue result = zx_array(r, NULL, 0);
  do {
    push(&m, result, read_line(&m, input, &cursor, cursor.offset));
  } while (!cursor.done);
  return result;
}

static ZxValue next(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  Source input = source(count ? args[0] : zx_void());
  Markdown m = markdown(r);
  Cursor cursor = {.fence_value = slice(&m, input, 0, 0)};
  size_t start_offset = 0;
  if (count > 1 && args[1].type != ZX_VOID) {
    ZxValue from = zx_get(r, args[1], m.cursor_keys[0]);
    double position = from.type == ZX_VOID
                          ? 0
                          : zx_check_number(&from, 1, 0, "index requires a number");
    start_offset = offset(position, input.length);
    cursor.offset = position <= -1 ? 0 : start_offset;
    cursor.fence_value = zx_get(r, args[1], m.cursor_keys[1]);
    Source fence = source(cursor.fence_value);
    cursor.fence = fence.length == 1 ? fence.text[0] : 0;
    cursor.width = zx_get(r, args[1], m.cursor_keys[2]).number;
    cursor.indent = zx_get(r, args[1], m.cursor_keys[3]).number;
  }
  ZxValue line = read_line(&m, input, &cursor, start_offset);
  ZxValue step = zx_void();
  if (!cursor.done) {
    ZxValue items[] = {zx_number((double)cursor.offset), cursor.fence_value,
                       zx_number(cursor.width), zx_number(cursor.indent)};
    step = zx_object(r, m.cursor_keys, items, 4);
  }
  ZxValue result[] = {line, step};
  return zx_object(r, m.step_keys, result, 2);
}

void zx_text_markdown_register(ZxRuntime *r) {
  zx_register_native(r, "text.markdownLines", lines);
  zx_register_native(r, "text.markdownNext", next);
}
