#include "value.h"
#include "markdown_format.h"

#include <math.h>
#include <stdbool.h>
#include <string.h>

typedef struct {
  zx_value text;
  size_t start, length;
} Source;

enum { PLAIN, STRONG, EMPHASIS, CODE, LINK, STRONG_EMPHASIS };

enum { PARAGRAPH, HEADING, QUOTE, BULLET, ORDERED, CODE_BLOCK, RULE, BLANK };

typedef struct {
  zx_value styles[6], kinds[8], span_keys[3], line_keys[8], cursor_keys[4],
      step_keys[2], syntax;
  bool editing;
} Markdown;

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
  text = zxv_to_string(text);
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

static unsigned format_read(const void *context, size_t offset) {
  return at_code((const Source *)context, offset);
}

static ZxMarkdownSource format_source(const Source *source) {
  return (ZxMarkdownSource){source, source->length, format_read};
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
    size_t count = (size_t)zxv_length(m->syntax);
    if (count >= 4 &&
        zxv_as_number(zxv_get(m->syntax, zxv_number(count - 3))) == (double)start &&
        zxv_as_number(zxv_get(m->syntax, zxv_number(count - 2))) == (double)end) {
      zxv_set(m->syntax, zxv_number(count - 3), zxv_number(from));
      zxv_set(m->syntax, zxv_number(count - 2), zxv_number(to));
      return;
    }
    push(m->syntax, zxv_number(start));
    push(m->syntax, zxv_number(from));
    push(m->syntax, zxv_number(to));
    push(m->syntax, zxv_number(end));
  }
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

static zx_value node_field(zx_value node, const char *key) {
  return zxv_get(node, zxv_string(key));
}

/* Project the shared inline tree into display spans and caret marker ranges.
 * Source lengths, not normalized display text, advance the caret. */
static void node_spans(Markdown *m, zx_value spans, zx_value nodes, size_t offset,
                       int base, long strong, long emphasis) {
  for (size_t i = 0; i < (size_t)zxv_length(nodes); i++) {
    zx_value node = zxv_get(nodes, zxv_number(i));
    zx_value raw = node_field(node, "source"), text = node_field(node, "text");
    zx_value kind = node_field(node, "kind"), children = node_field(node, "children");
    size_t width = (size_t)zxv_length(raw), opening = 0, closing = 0;
    bool is_strong = zxv_equal(kind, zxv_string("strong"));
    bool is_em = zxv_equal(kind, zxv_string("em"));
    bool link = zxv_equal(kind, zxv_string("link"));
    bool image = zxv_equal(kind, zxv_string("image"));
    bool code = zxv_equal(kind, zxv_string("codespan"));
    bool escape = zxv_equal(kind, zxv_string("escape"));
    if (is_strong || is_em) {
      opening = closing = is_strong ? 2 : 1;
    } else if (code) {
      while (opening < width && zxv_char_code(raw, opening) == '`') {
        opening++;
      }
      closing = opening;
    } else if (escape) {
      opening = 1;
    } else if (link && zxv_char_code(raw, 0) == '[') {
      opening = 1;
      size_t label = (size_t)zxv_length(text);
      closing = width > label + opening ? width - label - opening : 0;
    } else if (link && zxv_char_code(raw, 0) == '<') {
      opening = closing = 1;
    }
    if (opening || closing) {
      syntax(m, offset, offset + opening, offset + width - closing, offset + width);
    }
    if (image) {
      span(m, spans, raw, styled(strong, emphasis, base), true);
    } else if (zxv_length(children)) {
      node_spans(m, spans, children, offset + opening, link ? LINK : base,
                 strong + is_strong, emphasis + is_em);
    } else if (zxv_is_string(text)) {
      zx_value displayed = code ? text_slice(raw, opening, width - closing) : text;
      span(m, spans, displayed, code ? CODE : styled(strong, emphasis, base), false);
    } else if (zxv_equal(kind, zxv_string("br"))) {
      span(m, spans, zxv_string("\n"), base, false);
    }
    offset += width;
  }
}

static void inline_spans(Markdown *m, zx_value spans, const Source *s, size_t from,
                         size_t to, int base, long strong, long emphasis,
                         bool allow_links) {
  (void)allow_links;
  zx_value nodes = zxv_call2(zxv_import("./markdown_format.c", "parseInline"),
                             slice(s, from, to), zxv_undefined());
  node_spans(m, spans, nodes, from, base, strong, emphasis);
}

static bool bullet(unsigned marker) {
  return marker == '-' || marker == '*' || marker == '+';
}

static void preview(Markdown *m, const Source *s, size_t start, size_t end,
                    zx_value *parts) {
  size_t from = 0, to = end;
  unsigned first = at_code(s, start);
  ZxMarkdownSource input = format_source(s);
  ZxMarkdownMarker marker;
  if (first == '#') {
    if (zx_md_heading(&input, start, end, false, &marker)) {
      size_t after = marker.marker.end;
      parts[1] = m->kinds[HEADING];
      parts[2] = zxv_number((double)(after - start));
      parts[3] = slice(s, start, after);
      from = skip_blanks(s, after, end);
      to = zx_md_heading_content_end(&input, from, end);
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
      if (zx_md_rule(&input, start, end, &marker)) {
        size_t after = marker.marker.end;
        parts[1] = m->kinds[RULE];
        parts[3] = slice(s, start, after);
        return;
      }
    }
    if (zx_md_list_marker(&input, start, end, &marker)) {
      size_t after = marker.marker.end;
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
  ZxMarkdownSource input = format_source(s);
  ZxMarkdownMarker marker;
  bool candidate =
      start == spaces && start <= 3 && zx_md_fence(&input, start, end, false, &marker);
  size_t after = candidate ? marker.marker.end : start;
  size_t count = after - start;
  bool opening = candidate && zx_md_fence(&input, start, end, true, &marker);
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
  } else if (opening) {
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
