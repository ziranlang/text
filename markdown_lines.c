#include "value.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

#define MAX_RUNS 64
#define MAX_LINKS 16

typedef struct {
  zx_value text;
  size_t start, length;
} Source;

enum { PLAIN, STRONG, EMPHASIS, CODE, LINK, STRONG_EMPHASIS };

enum { PARAGRAPH, HEADING, QUOTE, BULLET, ORDERED, CODE_BLOCK, RULE, BLANK };

enum { CODE_TOKEN, LINK_TOKEN, IMAGE_TOKEN };

typedef struct {
  zx_value styles[6], kinds[8], span_keys[3], line_keys[8], cursor_keys[4],
      step_keys[2], syntax;
  bool editing;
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
  zx_value fence_value;
  bool done;
} Cursor;

static void names(zx_value *values, const char *const *list, size_t count) {
  for (size_t at = 0; at < count; at++) {
    values[at] = zxv_string(list[at]);
  }
}

static void markdown(Markdown *m) {
  static const char *const styles[] = {"plain", "strong", "emphasis",
                                       "code",  "link",   "strong-emphasis"};
  static const char *const kinds[] = {"paragraph", "heading", "quote", "bullet",
                                      "ordered",   "code",    "rule",  "blank"};
  static const char *const span_keys[] = {"text", "style", "image"};
  static const char *const line_keys[] = {"text",         "kind",      "level",
                                          "marker",       "spans",     "syntax",
                                          "contentStart", "contentEnd"};
  static const char *const cursor_keys[] = {"offset", "fence", "width", "indent"};
  static const char *const step_keys[] = {"line", "next"};
  names(m->styles, styles, 6);
  names(m->kinds, kinds, 8);
  names(m->span_keys, span_keys, 3);
  m->editing = false;
  names(m->line_keys, line_keys, 8);
  names(m->cursor_keys, cursor_keys, 4);
  names(m->step_keys, step_keys, 2);
}

static void source(Source *input, zx_value text) {
  require_string(text, "Markdown requires text");
  input->text = text;
  input->start = 0;
  input->length = (size_t)zxv_length(text);
}

static zx_value slice(const Source *s, size_t start, size_t end) {
  return text_slice(s->text, (double)(s->start + start),
                    (double)(s->start + (end > start ? end : start)));
}

static unsigned at_code(const Source *s, size_t at) {
  return at < s->length ? (unsigned)zxv_char_code(s->text, (double)(s->start + at)) : 0;
}

static zx_value object(const zx_value *keys, const zx_value *items, size_t count) {
  zx_value result = zxv_object();
  for (size_t i = 0; i < count; i++) {
    zxv_set(result, keys[i], items[i]);
  }
  return result;
}

static bool blank(unsigned code) {
  return code == ' ' || code == '\t';
}

static bool punctuation(unsigned code) {
  return (code >= 33 && code <= 47) || (code >= 58 && code <= 64) ||
         (code >= 91 && code <= 96) || (code >= 123 && code <= 126);
}

static bool escaped(const Source *s, size_t at, size_t end) {
  return at_code(s, at) == '\\' && at + 1 < end && punctuation(at_code(s, at + 1));
}

static size_t skip_blanks(const Source *s, size_t at, size_t end) {
  while (at < end && blank(at_code(s, at))) {
    at++;
  }
  return at;
}

static size_t run_end(const Source *s, size_t at, size_t end, unsigned marker) {
  while (at < end && at_code(s, at) == marker) {
    at++;
  }
  return at;
}

/* Keep source positions only for editable documents. Ranges use the same UTF-16
 * offsets as the native caret. Paired markers can be nested. */
static void syntax(Markdown *m, size_t start, size_t from, size_t to, size_t end) {
  if (m->editing) {
    push(m->syntax, zxv_number(start));
    push(m->syntax, zxv_number(from));
    push(m->syntax, zxv_number(to));
    push(m->syntax, zxv_number(end));
  }
}

static zx_value unescape(Markdown *m, const Source *s, size_t start, size_t end) {
  size_t at = start;
  while (at < end && !escaped(s, at, end)) {
    at++;
  }
  if (at == end) {
    return slice(s, start, end);
  }
  zx_value parts = zxv_array();
  push(parts, slice(s, start, at));
  syntax(m, at, at + 1, at + 2, at + 2);
  start = ++at;
  while (at < end) {
    if (escaped(s, at, end)) {
      push(parts, slice(s, start, at));
      syntax(m, at, at + 1, at + 2, at + 2);
      start = ++at;
    }
    at++;
  }
  push(parts, slice(s, start, end));
  return join_parts(parts, 0, zxv_length(parts));
}

static void delimiter(Delimiter *run, const Source *s, size_t start, size_t end,
                      size_t from, size_t to) {
  unsigned marker = at_code(s, start);
  bool before_space = start == from || blank(at_code(s, start - 1));
  bool after_space = end == to || blank(at_code(s, end));
  bool before_punctuation = !before_space && punctuation(at_code(s, start - 1));
  bool after_punctuation = !after_space && punctuation(at_code(s, end));
  bool left =
      !after_space && (!after_punctuation || before_space || before_punctuation);
  bool right =
      !before_space && (!before_punctuation || after_space || after_punctuation);
  memset(run, 0, sizeof *run);
  run->start = start;
  run->end = end;
  run->available = end - start;
  run->marker = marker;
  run->can_open = left && (marker == '*' || !right || before_punctuation);
  run->can_close = right && (marker == '*' || !left || after_punctuation);
}

static void pair_delimiters(Markdown *m, Delimiter *runs, size_t count) {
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
      size_t from = opener->end - opener->opening, to = closer->start + closer->closing;
      syntax(m, from - matched, from, to, to + matched);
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

static bool link_at(const Source *s, size_t start, size_t end, Token *token) {
  bool image = at_code(s, start) == '!';
  size_t from = start + (image ? 2 : 1), to = from;
  while (to < end && at_code(s, to) != ']' && at_code(s, to) != '[') {
    to += escaped(s, to, end) ? 2 : 1;
  }
  if (at_code(s, to) != ']' || to + 1 >= end || at_code(s, to + 1) != '(') {
    return false;
  }
  size_t close = to + 2;
  while (close < end && at_code(s, close) != ')' && !blank(at_code(s, close))) {
    close++;
  }
  if (close >= end || close == to + 2 || at_code(s, close) != ')') {
    return false;
  }
  token->start = start;
  token->end = close + 1;
  token->from = from;
  token->to = to;
  token->kind = image ? IMAGE_TOKEN : LINK_TOKEN;
  return true;
}

static bool code_at(const Source *s, size_t start, size_t from, size_t end,
                    Token *token) {
  for (size_t at = from; at < end;) {
    if (at_code(s, at) != '`') {
      at++;
      continue;
    }
    size_t close = run_end(s, at, end, '`');
    if (close - at == from - start) {
      token->start = start;
      token->end = close;
      token->from = from;
      token->to = at;
      token->kind = CODE_TOKEN;
      return true;
    }
    at = close;
  }
  return false;
}

static void span(Markdown *m, zx_value spans, zx_value text, int style, bool image) {
  zx_value items[] = {text, m->styles[style], zxv_boolean(true)};
  push(spans, object(m->span_keys, items, image ? 3 : 2));
}

static int styled(long strong, long emphasis, int base) {
  if (strong > 0) {
    return emphasis > 0 ? STRONG_EMPHASIS : STRONG;
  }
  return emphasis > 0 ? EMPHASIS : base;
}

static void inline_spans(Markdown *m, zx_value spans, const Source *s, size_t from,
                         size_t to, int base, long strong, long emphasis,
                         bool allow_links);

static size_t inline_batch(Markdown *m, zx_value spans, const Source *s, size_t from,
                           size_t to, int base, long strong, long emphasis,
                           bool allow_links) {
  Delimiter runs[MAX_RUNS];
  Token tokens[MAX_RUNS + MAX_LINKS];
  size_t run_count = 0, token_count = 0, links = 0, link_attempts = 0,
         code_attempts = 0;
  for (size_t at = from; at < to;) {
    if (escaped(s, at, to)) {
      at += 2;
      continue;
    }
    unsigned marker = at_code(s, at);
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
        // Keep complete pairs when a long paragraph fills the delimiter
        // table. Start the next bounded batch at this unconsumed marker.
        to = at;
        break;
      }
      delimiter(&runs[run_count++], s, at, end, from, to);
    }
    if (found) {
      memcpy(&tokens[token_count++], &token, sizeof token);
      end = token.end;
    }
    at = end;
  }
  pair_delimiters(m, runs, run_count);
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
      Delimiter *run = &runs[run_index++];
      strong -= run->strong_closed;
      emphasis -= run->emphasis_closed;
      if (run->available) {
        span(m, spans, slice(s, run->start + run->closing, run->end - run->opening),
             styled(strong, emphasis, base), false);
      }
      strong += run->strong_opened;
      emphasis += run->emphasis_opened;
      start = run->end;
    } else {
      Token *token = &tokens[token_index++];
      if (token->kind != IMAGE_TOKEN) {
        syntax(m, token->start, token->from, token->to, token->end);
      }
      if (token->kind == LINK_TOKEN) {
        inline_spans(m, spans, s, token->from, token->to, LINK, strong, emphasis,
                     false);
      } else if (token->kind == IMAGE_TOKEN) {
        span(m, spans, slice(s, token->start, token->end), style, true);
      } else {
        span(m, spans, slice(s, token->from, token->to), CODE, false);
      }
      start = token->end;
    }
  }
  if (start < to) {
    span(m, spans, unescape(m, s, start, to), styled(strong, emphasis, base), false);
  }
  return to;
}

static void inline_spans(Markdown *m, zx_value spans, const Source *s, size_t from,
                         size_t to, int base, long strong, long emphasis,
                         bool allow_links) {
  while (from < to) {
    from = inline_batch(m, spans, s, from, to, base, strong, emphasis, allow_links);
  }
}

static size_t heading_end(const Source *s, size_t start, size_t end) {
  size_t tail = end;
  while (tail > start && blank(at_code(s, tail - 1))) {
    tail--;
  }
  size_t after = tail;
  while (tail > start && at_code(s, tail - 1) == '#') {
    tail--;
  }
  if (tail == after || (tail > start && !blank(at_code(s, tail - 1)))) {
    return end;
  }
  while (tail > start && blank(at_code(s, tail - 1))) {
    tail--;
  }
  return tail;
}

static size_t rule_end(const Source *s, size_t from, size_t end, unsigned marker) {
  size_t count = 0, last = from;
  for (size_t at = from; at < end; at++) {
    if (at_code(s, at) == marker) {
      count++;
      last = at + 1;
    } else if (!blank(at_code(s, at))) {
      return from;
    }
  }
  return count >= 3 ? last : from;
}

static bool bullet(unsigned marker) {
  return marker == '-' || marker == '*' || marker == '+';
}

static size_t list_end(const Source *s, size_t from, size_t end) {
  size_t at = from + 1;
  if (!bullet(at_code(s, from))) {
    at = from;
    while (at < end && at - from < 10 && at_code(s, at) >= '0' &&
           at_code(s, at) <= '9') {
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

static void preview(Markdown *m, const Source *s, size_t start, size_t end,
                    zx_value *parts) {
  size_t from = 0, to = end;
  unsigned first = at_code(s, start);
  if (first == '#') {
    size_t after = run_end(s, start, end, first);
    if (after - start <= 6 && (after == end || blank(at_code(s, after)))) {
      parts[1] = m->kinds[HEADING];
      parts[2] = zxv_number((double)(after - start));
      parts[3] = slice(s, start, after);
      from = skip_blanks(s, after, end);
      to = heading_end(s, from, end);
    }
  } else if (first == '>') {
    parts[1] = m->kinds[QUOTE];
    parts[3] = slice(s, start, start + 1);
    from = start + 1;
    if (from < end && blank(at_code(s, from))) {
      from++;
    }
  } else {
    if (first == '-' || first == '*' || first == '_') {
      size_t after = rule_end(s, start, end, first);
      if (after != start) {
        parts[1] = m->kinds[RULE];
        parts[3] = slice(s, start, after);
        return;
      }
    }
    size_t after = list_end(s, start, end);
    if (after != start) {
      parts[1] = m->kinds[bullet(first) ? BULLET : ORDERED];
      parts[3] = slice(s, start, after);
      from = skip_blanks(s, after, end);
    }
  }
  if (m->editing) {
    parts[6] = zxv_number(from);
    parts[7] = zxv_number(to);
  }
  inline_spans(m, parts[4], s, from, to, PLAIN, 0, 0, true);
}

static size_t offset(double value, size_t length) {
  value = value != value ? 0 : value < 0 ? ceil(value) : floor(value);
  if (value < 0) {
    value += (double)length;
  }
  return value <= 0 ? 0 : value >= (double)length ? length : (size_t)value;
}

static zx_value read_line(Markdown *m, const Source *full, Cursor *cursor,
                          size_t start_offset) {
  size_t separator = cursor->offset;
  while (separator < full->length && at_code(full, separator) != '\n') {
    separator++;
  }
  cursor->done = separator == full->length;
  cursor->offset = cursor->done ? full->length : separator + 1;
  Source line = {full->text, full->start + start_offset,
                 separator > start_offset ? separator - start_offset : 0};
  Source *s = &line;
  size_t end = s->length;
  if (!cursor->done && end && at_code(s, end - 1) == '\r') {
    end--;
  }
  zx_value parts[] = {slice(s, 0, s->length), m->kinds[PARAGRAPH], zxv_number(0),
                      slice(s, 0, 0),         zxv_array(),         zxv_undefined(),
                      zxv_number(0),          zxv_number(end)};
  if (m->editing) {
    m->syntax = parts[5] = zxv_array();
  }
  size_t start = skip_blanks(s, 0, end);
  size_t spaces = run_end(s, 0, end, ' ');
  unsigned first = at_code(s, start);
  bool fence_start = start == spaces && start <= 3 && (first == '`' || first == '~');
  size_t after = fence_start ? run_end(s, start, end, first) : start;
  size_t count = after - start;
  bool backtick_suffix = false;
  if (first == '`' && count >= 3) {
    for (size_t i = after; i < end; i++) {
      if (at_code(s, i) == '`') {
        backtick_suffix = true;
        break;
      }
    }
  }
  if (zxv_length(cursor->fence_value)) {
    parts[1] = m->kinds[CODE_BLOCK];
    if (cursor->fence == first && (double)count >= cursor->width &&
        skip_blanks(s, after, end) == end) {
      parts[3] = slice(s, start, after);
      cursor->fence = 0;
      cursor->fence_value = slice(s, 0, 0);
    } else if (end > 0) {
      double indentation = cursor->indent != cursor->indent  ? 0
                           : cursor->indent < (double)spaces ? cursor->indent
                                                             : (double)spaces;
      size_t content = offset(indentation, s->length);
      if (content < end) {
        span(m, parts[4], slice(s, content, end), CODE, false);
      }
    }
  } else if (count >= 3 && !backtick_suffix) {
    parts[1] = m->kinds[CODE_BLOCK];
    parts[3] = slice(s, start, after);
    cursor->fence = first;
    cursor->fence_value = slice(s, start, start + 1);
    cursor->width = (double)count;
    cursor->indent = (double)start;
  } else if (start == end) {
    parts[1] = m->kinds[BLANK];
  } else if (spaces >= 4 || at_code(s, spaces) == '\t') {
    parts[1] = m->kinds[CODE_BLOCK];
    size_t indentation = spaces >= 4 ? 4 : spaces + 1;
    span(m, parts[4], slice(s, indentation, end), CODE, false);
  } else {
    preview(m, s, start, end, parts);
  }
  return object(m->line_keys, parts, m->editing ? 8 : 5);
}

static zx_value lines(zx_value text, bool editing) {
  Source input;
  source(&input, text);
  Markdown m;
  markdown(&m);
  m.editing = editing;
  Cursor cursor = {.fence_value = zxv_string("")};
  zx_value result = zxv_array();
  do {
    push(result, read_line(&m, &input, &cursor, cursor.offset));
  } while (!cursor.done);
  return result;
}

zx_value zx_text_markdown_lines(zx_value text) {
  return lines(text, false);
}

zx_value zx_text_markdown_editable(zx_value text) {
  return lines(text, true);
}

static double property_number(zx_value value) {
  if (zxv_is_number(value)) {
    return zxv_as_number(value);
  }
  return zxv_equal(value, zxv_boolean(1)) ? 1 : 0;
}

zx_value zx_text_markdown_next(zx_value text, zx_value state) {
  Source input;
  source(&input, text);
  Markdown m;
  markdown(&m);
  Cursor cursor = {.fence_value = zxv_string("")};
  size_t start_offset = 0;
  if (!zxv_equal(state, zxv_undefined())) {
    zx_value from = zxv_get(state, m.cursor_keys[0]);
    double position = zxv_equal(from, zxv_undefined())
                          ? 0
                          : checked_number(from, "bad argument #1 to 'index requires a "
                                                 "number' (number expected, got ");
    start_offset = offset(position, input.length);
    cursor.offset = position <= -1 ? 0 : start_offset;
    cursor.fence_value = zxv_get(state, m.cursor_keys[1]);
    Source fence;
    source(&fence, cursor.fence_value);
    cursor.fence = fence.length == 1 ? at_code(&fence, 0) : 0;
    cursor.width = property_number(zxv_get(state, m.cursor_keys[2]));
    cursor.indent = property_number(zxv_get(state, m.cursor_keys[3]));
  }
  zx_value line = read_line(&m, &input, &cursor, start_offset);
  zx_value step = zxv_undefined();
  if (!cursor.done) {
    zx_value items[] = {zxv_number((double)cursor.offset), cursor.fence_value,
                        zxv_number(cursor.width), zxv_number(cursor.indent)};
    step = object(m.cursor_keys, items, 4);
  }
  zx_value result[] = {line, step};
  return object(m.step_keys, result, 2);
}
