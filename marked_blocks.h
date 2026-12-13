static Value blockTokens(Value lexer, Value source, Value tokens, bool top);

static bool ruleLine(Value s, int a, int e) {
  int marker = ch(s, a), count = 0;
  if (!oneof(marker, "-_*")) {
    return false;
  }
  for (int i = a; i < e; i++) {
    if (ch(s, i) == marker) {
      count++;
    } else if (!blank(ch(s, i))) {
      return false;
    }
  }
  return count >= 3;
}

static int headingEnd(Value s, int a, int end, bool pedantic) {
  int b = repeat(s, a, '#');
  return b > a && b - a <= 6 && (b == end || blank(ch(s, b)) || pedantic) ? b : 0;
}

static int fenceEnd(Value s, int a, int end) {
  int c = ch(s, a);
  if (!oneof(c, "`~")) {
    return 0;
  }
  int b = repeat(s, a, c);
  if (b - a < 3) {
    return 0;
  }
  if (c == '`') {
    int backtick = find(s, b, "`");
    if (backtick >= 0 && backtick < end) {
      return 0;
    }
  }
  return b;
}

static Value fenced(Value s, int indent, int first) {
  int b = fenceEnd(s, indent, first);
  if (!b) {
    return missing();
  }
  int marker = ch(s, indent), width = b - indent, end = length(s);
  Value lines = array();
  for (int i = first + 1; i < length(s);) {
    int a = skip(s, i), e = endline(s, i), after = repeat(s, a, marker);
    if (a - i <= 3 && after - a >= width && skip(s, after) == e) {
      end = e;
      break;
    }
    push(lines, slice(s, a - i < indent ? a : i + indent, e));
    i = e + 1;
  }
  Value text = zxv_method1(lines, "join", str("\n"));
  if (length(lines) && !truth(at(lines, length(lines) - 1))) {
    text = concat(text, str("\n"));
  }
  Value t = textToken("code", slice(s, 0, end), text);
  set(t, "lang", unescape(trim(slice(s, b, first))));
  return t;
}

static Value indented(Value s) {
  int end = 0;
  Value lines = array();
  int blanks = 0, lastContent = 0, contentLines = 0;
  for (int i = 0; i < length(s);) {
    int e = endline(s, i), a = i;
    while (a < e && a - i < 4 && ch(s, a) == ' ') {
      a++;
    }
    if (a - i < 4 && ch(s, a) == '\t') {
      a++;
    } else if (a - i < 4) {
      if (a != e) {
        break;
      }
      blanks++;
      i = e + 1;
      continue;
    }
    while (blanks > 0) {
      push(lines, str(""));
      blanks--;
    }
    push(lines, slice(s, a, e));
    if (skip(s, a) < e) {
      lastContent = e;
      contentLines = length(lines);
    }
    end = e;
    i = e + 1;
  }
  if (!end) {
    return missing();
  }
  if (lastContent && lastContent < end && end < length(s)) {
    end = lastContent;
    lines = zxv_method2(lines, "slice", num(0), num(contentLines));
  }
  // Indented code owns a single line ending, unlike heading and paragraph
  // tokens whose lexer appends the terminating newline to raw alone.
  if (end < length(s) &&
      (end + 1 == length(s) || skip(s, end + 1) < endline(s, end + 1))) {
    end++;
    push(lines, str(""));
  }
  Value t = textToken("code", slice(s, 0, end), zxv_method1(lines, "join", str("\n")));
  set(t, "codeBlockStyle", str("indented"));
  return t;
}

// Structural tabs advance to a four-column stop. Only consume indentation,
// preserving tabs in source text, code spans and fenced code.
static int indentColumns(Value s, int start, int end, int column) {
  for (int i = start; i < end; i++) {
    column += ch(s, i) == '\t' ? 4 - column % 4 : 1;
  }
  return column;
}

static Value afterIndent(Value s, int start, int end, int column, int target) {
  int nonblank = skip(s, start);
  column = indentColumns(s, start, nonblank, column);
  Value result = slice(s, nonblank, end);
  if (column > target) {
    result = concat(zxv_method1(str(" "), "repeat", num(column - target)), result);
  }
  return result;
}

typedef struct {
  int marker, start, indent, markerEnd, content;
  bool ordered;
} Bullet;

static bool bullet(Value s, int i, Bullet *b) {
  int a = skip(s, i), p = a;
  if (indentColumns(s, i, a, 0) > 3) {
    return false;
  }
  b->ordered = digit(ch(s, p));
  b->start = 0;
  if (b->ordered) {
    while (digit(ch(s, p))) {
      if (p - a >= 9) {
        return false;
      }
      b->start = b->start * 10 + ch(s, p++) - '0';
    }
    if (!oneof(ch(s, p), ".)")) {
      return false;
    }
  } else if (!oneof(ch(s, p), "-+*")) {
    return false;
  }
  b->marker = ch(s, p++);
  b->markerEnd = p;
  if (ch(s, p) && ch(s, p) != '\n' && !blank(ch(s, p))) {
    return false;
  }
  int end = skip(s, p), padding = indentColumns(s, p, end, p - i) - (p - i);
  b->content = end;
  if (!ch(s, end) || ch(s, end) == '\n' || padding > 4) {
    padding = 1;
  }
  b->indent = p - i + padding;
  return true;
}

static bool blockTag(Value name) {
  Value tags =
      str(" address article aside base basefont blockquote body caption center col "
          "colgroup dd details dialog dir div dl dt fieldset figcaption figure footer "
          "form frame frameset h1 h2 h3 h4 h5 h6 head header hr html iframe legend li "
          "link main menu menuitem nav noframes ol optgroup option p param search "
          "section source summary table tbody td tfoot th thead title tr track ul pre "
          "script style textarea ");
  return zxv_as_number(zxv_method1(tags, "indexOf", wrap(" ", name, " "))) >= 0;
}

static Value tagName(Value s, int a) {
  int i = a + 1 + (ch(s, a + 1) == '/'), b = i;
  while (letter(ch(s, b)) || digit(ch(s, b)) || ch(s, b) == '-') {
    b++;
  }
  return lower(slice(s, i, b));
}

static bool interrupts(Value s, int i, int e, bool pedantic) {
  int a = skip(s, i);
  if (a == e) {
    return true;
  }
  if (a - i > 3) {
    return false;
  }
  if (ch(s, a) == '>' || headingEnd(s, a, e, pedantic) || ruleLine(s, a, e)) {
    return true;
  }
  if (pedantic) {
    return false;
  }
  Bullet b;
  if (bullet(s, i, &b) && (!b.ordered || b.start == 1) && b.content < e) {
    return true;
  }
  if (fenceEnd(s, a, e)) {
    return true;
  }
  if (ch(s, a) != '<') {
    return false;
  }
  Value name = tagName(s, a);
  if (ch(s, a + 1) == '/' && (is(name, "pre") || is(name, "script") ||
                              is(name, "style") || is(name, "textarea"))) {
    return false;
  }
  return blockTag(name) || oneof(ch(s, a + 1), "!?");
}

static Value blockHtml(Value s, int a, int first) {
  if (ch(s, a) != '<') {
    return missing();
  }
  Value name = tagName(s, a);
  bool pre = is(name, "script") || is(name, "pre") || is(name, "style") ||
             is(name, "textarea");
  int end = first;
  if (pre || oneof(ch(s, a + 1), "!?")) {
    Value closing = pre ? wrap("</", name, ">")
                        : str(starts(s, a, "<!--")        ? "-->"
                              : starts(s, a, "<?")        ? "?>"
                              : starts(s, a, "<![CDATA[") ? "]]>"
                                                          : ">");
    int close = (int)zxv_as_number(zxv_method1(lower(s), "indexOf", closing));
    end = close < 0 ? length(s) : endline(s, close + length(closing));
  } else {
    int finish = tagEnd(tail(s, a));
    if (!blockTag(name) && (!finish || skip(s, a + finish) != first)) {
      return missing();
    }
    while (end + 1 < length(s)) {
      int next = endline(s, end + 1);
      if (skip(s, end + 1) == next) {
        break;
      }
      end = next;
    }
  }
  Value raw = slice(s, 0, end);
  return record("type", str("html"), "block", boolean(true), "raw", raw, "text", raw,
                "pre", boolean(pre && !is(name, "textarea")));
}

static Value blockQuote(Value lexer, Value s) {
  Value lines = array();
  int end = 0, marker = 0, width = 0;
  bool paragraphOpen = false;
  for (int i = 0; i < length(s);) {
    int a = skip(s, i), e = endline(s, i);
    Value line;
    if (a - i <= 3 && ch(s, a) == '>') {
      int begin = a + 1;
      line = afterIndent(s, begin, e, begin - i, begin - i + 1);
      int p = skip(line, 0), n = length(line), fence = fenceEnd(line, p, n);
      if (marker) {
        if (p <= 3 && repeat(line, p, marker) - p >= width &&
            skip(line, repeat(line, p, marker)) == n) {
          marker = 0;
        }
        paragraphOpen = false;
      } else if (p <= 3 && fence) {
        marker = ch(line, p);
        width = fence - p;
        paragraphOpen = false;
      } else {
        paragraphOpen =
            p < n && p < 4 && !headingEnd(line, p, n, false) && !ruleLine(line, p, n);
      }
    } else {
      if (!paragraphOpen || interrupts(s, i, e, false)) {
        break;
      }
      // Lazy continuation belongs to the open paragraph. A setext underline
      // without a quote marker must remain literal text in that paragraph.
      if (ch(s, a) == '=' && skip(s, repeat(s, a, '=')) == e) {
        line = concat(str("    "), slice(s, i, e));
      } else {
        line = slice(s, i, e);
      }
    }
    push(lines, line);
    end = e;
    i = e + 1;
  }
  Value text = zxv_method1(lines, "join", str("\n"));
  Value t = textToken("blockquote", slice(s, 0, end), text);
  Value state = field(lexer, "state"), outer = field(state, "inBlockquote");
  set(state, "inBlockquote", boolean(true));
  set(t, "tokens", blockTokens(lexer, text, array(), true));
  set(state, "inBlockquote", outer);
  return t;
}

static Value listBlock(Value lexer, Value s) {
  Bullet first;
  if (!bullet(s, 0, &first)) {
    return missing();
  }
  Value items = array();
  bool loose = false;
  int end = 0;
  Value options = field(lexer, "options");
  for (int start = 0; start < length(s);) {
    Bullet b;
    if (!bullet(s, start, &b) || b.marker != first.marker ||
        ruleLine(s, skip(s, start), endline(s, start))) {
      break;
    }
    int i = endline(s, start);
    int markerEnd = b.markerEnd;
    bool empty = b.content == i;
    Value firstLine =
        empty ? str("") : afterIndent(s, markerEnd, i, markerEnd - start, b.indent);
    Value lines = zxv_list(firstLine);
    end = i;
    int blanks = 0, next = -1;
    while (i + 1 < length(s)) {
      int pos = i + 1, e = endline(s, pos), a = skip(s, pos);
      if (a == e) {
        blanks++;
        i = e;
        continue;
      }
      int indent = indentColumns(s, pos, a, 0);
      if (indent < b.indent || (empty && blanks && length(lines) == 1)) {
        Bullet sibling = {0};
        if (bullet(s, pos, &sibling) || ruleLine(s, a, e)) {
          if (sibling.marker == first.marker && !ruleLine(s, a, e)) {
            next = pos;
          }
          break;
        }
        if (blanks || interrupts(s, pos, e, false)) {
          break;
        }
      }
      while (blanks > 0) {
        push(lines, str(""));
        blanks--;
      }
      push(lines,
           indent >= b.indent ? afterIndent(s, pos, e, 0, b.indent) : slice(s, pos, e));
      i = e;
      end = e;
    }
    if (next >= 0 && blanks) {
      loose = true;
      while (!empty && blanks-- > 0) {
        push(lines, str(""));
      }
    }
    Value text = zxv_method1(lines, "join", str("\n"));
    Value item = textToken("list_item", slice(s, start, next >= 0 ? next : end), text);
    push(items, item);
    if (next < 0) {
      break;
    }
    start = next;
  }
  if (!length(items)) {
    return missing();
  }
  for (int k = 0; k < length(items); k++) {
    Value item = at(items, k), text = field(item, "text"), tokens = array();
    bool task = gfm(options) && ch(text, 0) == '[' && oneof(ch(text, 1), " xX") &&
                ch(text, 2) == ']' && blank(ch(text, 3));
    set(item, "task", boolean(task));
    set(item, "tokens", tokens);
    Value checkbox = missing();
    if (task) {
      Value checked = boolean(ch(text, 1) != ' ');
      set(item, "checked", checked);
      checkbox = token("checkbox", concat(slice(text, 0, 3), str(" ")));
      set(checkbox, "checked", checked);
      text = tail(text, skip(text, 3));
      set(item, "text", text);
      push(tokens, checkbox);
    }
    // Only gaps between this item's own blocks make the list loose. Blank
    // lines inside fenced code or a nested list belong to the child token.
    blockTokens(lexer, text, tokens, false);
    for (int j = 1; j + 1 < length(tokens); j++) {
      if (is(field(at(tokens, j), "type"), "space")) {
        loose = true;
      }
    }
  }
  for (int k = 0; k < length(items); k++) {
    Value item = at(items, k), tokens = field(item, "tokens");
    set(item, "loose", boolean(loose));
    if (!loose) {
      continue;
    }
    for (int j = 0; j < length(tokens); j++) {
      if (is(field(at(tokens, j), "type"), "text")) {
        set(at(tokens, j), "type", str("paragraph"));
      }
    }
    if (flag(item, "task")) {
      Value checkbox = zxv_method0(tokens, "shift");
      Value p = at(tokens, 0);
      if (!is(field(p, "type"), "paragraph")) {
        p = textToken("paragraph", str(""), str(""));
        set(p, "tokens", array());
        zxv_method1(tokens, "unshift", p);
      }
      set(p, "text", concat(field(checkbox, "raw"), field(p, "text")));
      set(p, "raw", concat(field(checkbox, "raw"), field(p, "raw")));
      push(field(p, "tokens"), checkbox);
    }
  }
  return record("type", str("list"), "raw", slice(s, 0, end), "ordered",
                boolean(first.ordered), "start",
                first.ordered ? num(first.start) : str(""), "loose", boolean(loose),
                "items", items);
}

static Value splitCells(Value line) {
  Value cells = array();
  int start = ch(line, 0) == '|' ? 1 : 0;
  bool escaped = false;
  for (int i = start; i < length(line); i++) {
    int c = ch(line, i);
    if (c == '|' && !escaped) {
      push(cells, replace(trim(slice(line, start, i)), "\\|", "|"));
      start = i + 1;
    }
    escaped = c == '\\' && !escaped;
  }
  if (start < length(line)) {
    push(cells, replace(trim(tail(line, start)), "\\|", "|"));
  }
  return cells;
}

static Value tableRow(Value lexer, Value cells, Value align, bool header) {
  Value row = array();
  for (int i = 0; i < length(align); i++) {
    Value text = i < length(cells) ? at(cells, i) : str("");
    Value cell = record("text", text, "header", boolean(header), "align", at(align, i));
    push(row, queued(lexer, cell));
  }
  return row;
}

static Value tableBlock(Value lexer, Value s, int first) {
  if (first >= length(s) || !gfm(field(lexer, "options"))) {
    return missing();
  }
  int end = endline(s, first + 1);
  Value delimiter = trim(slice(s, first + 1, end));
  if (find(delimiter, 0, "|") < 0 && find(delimiter, 0, ":") < 0) {
    return missing();
  }
  Value marks = splitCells(delimiter), heads = splitCells(trim(slice(s, 0, first))),
        align = array();
  if (!length(marks) || length(marks) != length(heads)) {
    return missing();
  }
  for (int i = 0; i < length(marks); i++) {
    Value mark = at(marks, i);
    bool left = ch(mark, 0) == ':';
    int p = repeat(mark, left ? 1 : 0, '-');
    bool right = ch(mark, p) == ':';
    if (p == (int)left || p + (int)right != length(mark)) {
      return missing();
    }
    push(align, left    ? str(right ? "center" : "left")
                : right ? str("right")
                        : zxv_null());
  }
  Value header = tableRow(lexer, heads, align, true), rows = array();
  while (end + 1 < length(s)) {
    int next = endline(s, end + 1);
    if (interrupts(s, end + 1, next, false)) {
      break;
    }
    push(rows,
         tableRow(lexer, splitCells(trim(slice(s, end + 1, next))), align, false));
    end = next;
  }
  return record("type", str("table"), "raw", slice(s, 0, end), "header", header,
                "align", align, "rows", rows);
}

static Value paragraph(Value lexer, Value s, int first, bool heading, bool top) {
  int end = first;
  bool pedantic = flag(field(lexer, "options"), "pedantic");
  Value lines = zxv_list(slice(s, 0, first));
  while (end + 1 < length(s)) {
    int start = end + 1, a = skip(s, start), e = endline(s, start), c = ch(s, a);
    if (heading && a - start <= 3 && oneof(c, "=-") && skip(s, repeat(s, a, c)) == e) {
      Value t = textToken("heading", slice(s, 0, e), trim(slice(s, 0, end)));
      set(t, "depth", num(c == '=' ? 1 : 2));
      return queued(lexer, t);
    }
    if (interrupts(s, start, e, pedantic) && !(e == length(s) && a == e && e > start)) {
      break;
    }
    bool indent = !top || flag(field(lexer, "state"), "inBlockquote");
    bool setext = c == '=' && skip(s, repeat(s, a, c)) == e;
    push(lines, indent && !setext && indentColumns(s, start, a, 0) >= 4
                    ? afterIndent(s, start, e, 0, 4)
                    : slice(s, start, e));
    end = e;
  }
  if (heading) {
    return missing();
  }
  Value raw = slice(s, 0, end);
  return queued(lexer, textToken(top ? "paragraph" : "text", raw,
                                 zxv_method1(lines, "join", str("\n"))));
}

// A definition label can contain escaped brackets and soft line breaks,
// but may not be empty, nest another label, or span a blank line.
static int definitionLabelEnd(Value s, int a) {
  bool content = false;
  for (int i = a + 1; i < length(s); i++) {
    int c = ch(s, i);
    if (c == ']') {
      return content && ch(s, i + 1) == ':' ? i : -1;
    }
    if (c == '[' || (c == '\n' && ch(s, skip(s, i + 1)) == '\n')) {
      return -1;
    }
    if (c == '\\') {
      i++;
    }
    if (!white(c)) {
      content = true;
    }
  }
  return -1;
}

static const char *const blockNames[] = {
    "space", "code", "fences", "heading",  "hr",        "blockquote", "list",
    "html",  "def",  "table",  "lheading", "paragraph", "text"};

static Value blockRule(Value lexer, int rule, Value s, int a, int first) {
  bool pedantic = flag(field(lexer, "options"), "pedantic");
  int c = ch(s, a);
  if (rule == 0) {
    int i = 0;
    while (i < length(s) && ch(s, skip(s, i)) == '\n') {
      i = skip(s, i) + 1;
    }
    if (!i && a == length(s)) {
      i = a;
    }
    return i ? token("space", slice(s, 0, i)) : missing();
  }
  if (rule == 1) {
    return indentColumns(s, 0, a, 0) >= 4 ? indented(s) : missing();
  }
  if (a > 3 && rule < 11) {
    return missing();
  }
  switch (rule) {
  case 2:
    if (!pedantic && oneof(c, "`~")) {
      return fenced(s, a, first);
    }
    break;
  case 3: {
    int p = headingEnd(s, a, first, pedantic);
    if (!p) {
      break;
    }
    Value text = trim(slice(s, p, first));
    int n = length(text);
    while (n && ch(text, n - 1) == '#') {
      n--;
    }
    if (!n || pedantic || blank(ch(text, n - 1))) {
      text = trim(slice(text, 0, n));
    }
    Value t = textToken("heading", slice(s, 0, first), text);
    set(t, "depth", num(p - a));
    return queued(lexer, t);
  }
  case 4:
    if (ruleLine(s, a, first)) {
      return token("hr", slice(s, 0, first));
    }
    break;
  case 5:
    if (c == '>') {
      return blockQuote(lexer, s);
    }
    break;
  case 6:
    if (digit(c) || oneof(c, "*+-")) {
      return listBlock(lexer, s);
    }
    break;
  case 7:
    if (c == '<') {
      return blockHtml(s, a, first);
    }
    break;
  case 8:
    if (c == '[') {
      int close = definitionLabelEnd(s, a);
      if (close < 0) {
        break;
      }
      Value t = zxv_object();
      int end = destination(s, close + 2, true, t);
      if (end < 0) {
        break;
      }
      set(t, "type", str("def"));
      set(t, "raw", slice(s, 0, end));
      set(t, "tag", label(slice(s, a + 1, close)));
      return t;
    }
    break;
  case 9:
    return tableBlock(lexer, s, first);
  case 10:
  case 11:
  case 12:
    return paragraph(lexer, s, first, rule == 10, rule != 12);
  }
  return missing();
}

/* Recognize the block that starts `rest`. The built-in rules read only the
 * remaining source, so equal text always produces an equal block. */
static Value blockAt(Value lexer, Value rest, Value tokens, bool top) {
  Value options = field(lexer, "options"), custom = field(options, "tokenizer");
  int a = skip(rest, 0), e = endline(rest, 0);
  Value t = customToken(lexer, true, rest, tokens);
  for (int rule = 0; rule < 13 && !truth(t); rule++) {
    if (rule == 11 && !top) {
      continue;
    }
    Value input = rule == 11 ? beforeExtension(options, true, rest) : rest;
    Value fn = field(custom, blockNames[rule]);
    if (truth(fn)) {
      t = zxv_call1(fn, input);
      if (!equal(t, boolean(false))) {
        continue;
      }
    }
    t = blockRule(lexer, rule, input, a, e > length(input) ? length(input) : e);
  }
  advance(t);
  return t;
}

/* A single newline after a block extends that block's raw source. */
static bool trailingNewline(Value tokens, Value t) {
  Value raw = field(t, "raw");
  if (!is(field(t, "type"), "space") || length(raw) != 1 || !length(tokens)) {
    return false;
  }
  Value prev = at(tokens, length(tokens) - 1);
  set(prev, "raw", concat(field(prev, "raw"), raw));
  if (is(field(prev, "type"), "html")) {
    set(prev, "text", field(prev, "raw"));
  }
  return true;
}

/* The first definition of a label wins. */
static void define(Value links, Value t) {
  if (!is(field(t, "type"), "def")) {
    return;
  }
  Value key = field(t, "tag");
  if (!truth(zxv_get(links, key))) {
    zxv_set(links, key, record("href", field(t, "href"), "title", field(t, "title")));
  }
}

static Value blockTokens(Value lexer, Value source, Value tokens, bool top) {
  Value options = field(lexer, "options"),
        links = field(field(lexer, "tokens"), "links");
  Value s = flag(options, "pedantic") ? replace(source, "\t", "    ") : source;
  for (int i = 0; i < length(s);) {
    Value t = blockAt(lexer, tail(s, i), tokens, top);
    i += length(field(t, "raw"));
    if (trailingNewline(tokens, t)) {
      continue;
    }
    define(links, t);
    push(tokens, t);
  }
  return tokens;
}

static Value lex(Value lexer, Value source) {
  Value tokens = field(lexer, "tokens"), queue = field(lexer, "inlineQueue");
  blockTokens(lexer, normalize(source), tokens, true);
  for (int i = 0; i < length(queue); i++) {
    Value item = at(queue, i);
    set(field(lexer, "state"), "inRawBlock", boolean(false));
    inlineTokens(lexer, field(item, "src"), field(item, "tokens"));
  }
  set(lexer, "inlineQueue", array());
  return tokens;
}
