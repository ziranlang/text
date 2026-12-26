/* Public format API. The compatibility adapter uses the same grammar directly;
 * this entry exposes document nodes rather than upstream token objects. */
#ifndef ZIRAN_MARKDOWN_DOCUMENT_H
#define ZIRAN_MARKDOWN_DOCUMENT_H
#include "markdown_parser.h"

static Value formatOptions(Value input) {
  Value options = record("standard", boolean(true), "gfm", boolean(flag(input, "gfm")),
                         "breaks", boolean(flag(input, "breaks")), "pedantic",
                         boolean(flag(input, "pedantic")));
  set(options, "autolinks",
      equal(field(input, "autolinks"), missing()) ? boolean(flag(input, "gfm"))
                                                  : field(input, "autolinks"));
  set(options, "tagfilter",
      equal(field(input, "tagfilter"), missing()) ? boolean(flag(input, "gfm"))
                                                  : field(input, "tagfilter"));
  return options;
}

static Value formatLexer(Value options) {
  Value internal = formatOptions(options);
  set(internal, "sourcePositions", boolean(true));
  return createLexer(internal);
}

static Value formatNodes(Value tokens);

static Value formatNode(Value t) {
  Value kind = field(t, "type"), attributes = zxv_object(), keys = zxv_keys(t),
        children = field(t, "tokens");
  for (int i = 0; i < length(keys); i++) {
    Value key = at(keys, i);
    if (!is(key, "type") && !is(key, "raw") && !is(key, "text") && !is(key, "tokens") &&
        !is(key, "items") &&
        !(is(kind, "table") && (is(key, "header") || is(key, "rows")))) {
      zxv_set(attributes, key, zxv_get(t, key));
    }
  }
  if (is(kind, "list")) {
    children = field(t, "items");
  }
  Value nodes = formatNodes(children);
  if (is(kind, "table")) {
    push(nodes,
         record("kind", str("table_row"), "children", formatNodes(field(t, "header"))));
    Value rows = field(t, "rows");
    for (int i = 0; i < length(rows); i++) {
      push(nodes,
           record("kind", str("table_row"), "children", formatNodes(at(rows, i))));
    }
  }
  /* Table cells are structural records without a token type. List items
   * already carry the grammar kind list_item. */
  if (!truth(kind)) {
    kind = str("tablecell");
  }
  return record("kind", kind, "source", field(t, "raw"), "text", field(t, "text"),
                "attributes", attributes, "children", nodes);
}

static Value formatNodes(Value tokens) {
  Value result = array();
  if (equal(tokens, missing())) {
    return result;
  }
  for (int i = 0; i < length(tokens); i++) {
    push(result, formatNode(at(tokens, i)));
  }
  return result;
}

static Value formatTokens(Value nodes);

static Value formatToken(Value node) {
  Value t = copy(field(node, "attributes")), kind = field(node, "kind"),
        nodes = field(node, "children");
  set(t, "type", kind);
  if (!equal(field(node, "source"), missing())) {
    set(t, "raw", field(node, "source"));
  }
  if (!equal(field(node, "text"), missing())) {
    set(t, "text", field(node, "text"));
  }
  if (is(kind, "list")) {
    set(t, "items", formatTokens(nodes));
  } else if (is(kind, "table")) {
    set(t, "header", formatTokens(field(at(nodes, 0), "children")));
    Value rows = array();
    for (int i = 1; i < length(nodes); i++) {
      push(rows, formatTokens(field(at(nodes, i), "children")));
    }
    set(t, "rows", rows);
  } else if (length(nodes) || is(kind, "list_item")) {
    set(t, "tokens", formatTokens(nodes));
  }
  return t;
}

static Value formatTokens(Value nodes) {
  Value result = array();
  for (int i = 0; i < length(nodes); i++) {
    push(result, formatToken(at(nodes, i)));
  }
  return result;
}

/* CommonMark and GFM §2.3 apply before block or inline recognition. */
static Value standardText(Value source) {
  require_string(source, "Markdown requires text");
  Value text = zxv_to_string(source), nul = zxv_char(0);
  if (zxv_as_number(zxv_method1(text, "indexOf", nul)) < 0) {
    return text;
  }
  return zxv_method1(zxv_method1(text, "split", nul), "join", zxv_char(0xfffd));
}

static Value zx_format_document(Value source, Value options) {
  Value dialect = formatOptions(options), lexer = formatLexer(dialect),
        tokens = lex(lexer, standardText(source));
  return record("children", formatNodes(tokens), "references", field(tokens, "links"),
                "options", dialect);
}

static Value zx_format_inline(Value source, Value options) {
  return formatNodes(
      inlineTokens(formatLexer(options), normalize(standardText(source)), array()));
}

static Value zx_format_html(Value document, Value options) {
  Value dialect = equal(options, missing()) ? field(document, "options") : options;
  return render(formatOptions(dialect), formatTokens(field(document, "children")), 0);
}

/* Public C99 representation. Text and child arrays use portable ZX values;
 * no Marked constructors, defaults or compatibility token types are required. */
typedef struct {
  bool gfm, breaks, pedantic;
} ZxMarkdownDialect;

typedef struct {
  Value children, references;
  ZxMarkdownDialect dialect;
} ZxMarkdownDocument;

static Value zx_markdown_options(ZxMarkdownDialect dialect) {
  return formatOptions(record("gfm", boolean(dialect.gfm), "breaks",
                              boolean(dialect.breaks), "pedantic",
                              boolean(dialect.pedantic)));
}

static ZxMarkdownDocument zx_markdown_parse(Value source, ZxMarkdownDialect dialect) {
  Value document = zx_format_document(source, zx_markdown_options(dialect));
  return (ZxMarkdownDocument){field(document, "children"),
                              field(document, "references"), dialect};
}

static Value zx_markdown_inline(Value source, ZxMarkdownDialect dialect) {
  return zx_format_inline(source, zx_markdown_options(dialect));
}

static Value zx_markdown_html(ZxMarkdownDocument document) {
  return render(zx_markdown_options(document.dialect), formatTokens(document.children),
                0);
}
#endif
