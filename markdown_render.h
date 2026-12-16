/* Renderer and TextRenderer share traversal. Image descriptions keep literal
 * ampersands inside code and autolinks until the outer attribute is escaped. */
static const char *const renderNames[] = {
    "space",    "code",      "blockquote", "html",     "def",       "heading",
    "hr",       "list",      "listitem",   "checkbox", "paragraph", "table",
    "tablerow", "tablecell", "strong",     "em",       "codespan",  "br",
    "del",      "link",      "image",      "text"};
static Value render(Value options, Value tokens, int mode);
static Value renderOne(Value options, Value method, Value t, int mode);

static Value filterTags(Value text) {
  Value parts = array();
  int start = 0;
  for (int i = 0; i < length(text); i++) {
    if (ch(text, i) != '<') {
      continue;
    }
    int a = i + 1 + (ch(text, i + 1) == '/'), b = a;
    while (letter(ch(text, b))) {
      b++;
    }
    Value name = lower(slice(text, a, b));
    if (!(is(name, "title") || is(name, "textarea") || is(name, "style") ||
          is(name, "xmp") || is(name, "iframe") || is(name, "noembed") ||
          is(name, "noframes") || is(name, "script") || is(name, "plaintext")) ||
        (!white(ch(text, b)) && !oneof(ch(text, b), "/>"))) {
      continue;
    }
    push(parts, slice(text, start, i));
    push(parts, str("&lt;"));
    start = i + 1;
  }
  push(parts, tail(text, start));
  return join(parts);
}

static Value renderRow(Value options, Value cells) {
  Value parts = array();
  for (int i = 0; i < length(cells); i++) {
    push(parts, renderOne(options, str("tablecell"), at(cells, i), 0));
  }
  return renderOne(options, str("tablerow"), record("text", join(parts)), 0);
}

static Value paired(Value name, Value attr, Value body, bool newline) {
  Value parts = zxv_list(str("<"), name, attr, str(">"), body, str("</"), name,
                         str(newline ? ">\n" : ">"));
  return join(parts);
}

static Value renderBuiltin(Value options, Value method, Value t, int mode) {
  bool standard = flag(options, "standard");
  Value text = field(t, "text"), children = field(t, "tokens");
  if (mode) {
    if (is(method, "br")) {
      return str("\n");
    }
    if (is(method, "checkbox")) {
      return field(t, "raw");
    }
    if (mode == 2 &&
        (is(method, "codespan") || is(method, "escape") || flag(t, "autolink"))) {
      return escapeHtml(text, true);
    }
    return truth(children) ? render(options, children, mode) : text;
  }
  if (is(method, "space") || is(method, "def")) {
    return str("");
  }
  if (is(method, "html")) {
    if (standard && gfm(options) && flag(options, "tagfilter")) {
      text = filterTags(text);
    }
    if (standard && flag(t, "block") && length(text) &&
        ch(text, length(text) - 1) != '\n') {
      text = concat(text, str("\n"));
    }
    return text;
  }
  if (is(method, "text") || is(method, "escape")) {
    if (truth(children)) {
      return render(options, children, 0);
    }
    return flag(t, "escaped") ? text
           : standard         ? specEscape(text)
                              : escapeHtml(text, false);
  }
  if (is(method, "code")) {
    Value lang = flag(t, "lang") ? trim(field(t, "lang")) : str("");
    if (standard) {
      lang = specReferences(lang);
    }
    int i = 0;
    while (!white(ch(lang, i))) {
      i++;
    }
    Value opening = i ? wrap("<pre><code class=\"language-",
                             escapeHtml(slice(lang, 0, i), false), "\">")
                      : str("<pre><code>");
    if (length(text) && ch(text, length(text) - 1) != '\n') {
      text = concat(text, str("\n"));
    }
    return concat(opening,
                  concat(flag(t, "escaped")
                             ? text
                             : (standard ? specEscape(text) : escapeHtml(text, true)),
                         str("</code></pre>\n")));
  }
  if (is(method, "codespan")) {
    return wrap("<code>", (standard ? specEscape(text) : escapeHtml(text, true)),
                "</code>");
  }
  if (is(method, "hr")) {
    return str(standard ? "<hr />\n" : "<hr>\n");
  }
  if (is(method, "br")) {
    return str(standard ? "<br />\n" : "<br>");
  }
  if (is(method, "checkbox")) {
    return str(flag(t, "checked")
                   ? "<input checked=\"\" disabled=\"\" type=\"checkbox\"> "
                   : "<input disabled=\"\" type=\"checkbox\"> ");
  }
  if (is(method, "tablerow")) {
    return wrap("<tr>\n", text, "</tr>\n");
  }
  if (is(method, "table")) {
    Value parts = zxv_list(str("<table>\n<thead>\n"),
                           renderRow(options, field(t, "header")), str("</thead>\n")),
          rows = field(t, "rows");
    if (length(rows)) {
      push(parts, str(standard ? "<tbody>\n" : "<tbody>"));
      for (int i = 0; i < length(rows); i++) {
        push(parts, renderRow(options, at(rows, i)));
      }
      push(parts, str(standard ? "</tbody>\n" : "</tbody>"));
    }
    push(parts, str("</table>\n"));
    return join(parts);
  }
  if (is(method, "list")) {
    bool ordered = flag(t, "ordered");
    Value start = field(t, "start"), items = field(t, "items"),
          body = zxv_list(str("\n"));
    for (int i = 0; i < length(items); i++) {
      push(body, renderOne(options, str("listitem"), at(items, i), 0));
    }
    Value attr = ordered && !equal(start, num(1))
                     ? wrap(" start=\"", zxv_to_string(start), "\"")
                     : str("");
    return paired(str(ordered ? "ol" : "ul"), attr, join(body), true);
  }
  if (is(method, "link") || is(method, "image")) {
    bool image = is(method, "image"), literal = flag(t, "autolink");
    Value href = cleanUrl(standard && !literal ? specReferences(field(t, "href"))
                                               : field(t, "href"));
    Value body = literal           ? escapeHtml(text, true)
                 : truth(children) ? render(options, children, image ? 2 : 0)
                                   : text;
    if (equal(href, zxv_null())) {
      return image ? escapeHtml(body, false) : body;
    }
    Value parts =
        zxv_list(str(image ? "<img src=\"" : "<a href=\""),
                 (standard ? specEscape(href) : escapeHtml(href, literal)), str("\""));
    if (image) {
      push(parts, wrap(" alt=\"", escapeHtml(body, false), "\""));
    }
    if (flag(t, "title")) {
      push(parts, wrap(" title=\"",
                       (standard ? specEscape(specReferences(field(t, "title")))
                                 : escapeHtml(field(t, "title"), false)),
                       "\""));
    }
    push(parts, image ? str(standard ? " />" : ">") : wrap(">", body, "</a>"));
    return join(parts);
  }
  Value body = truth(children) ? render(options, children, 0) : text;
  if (is(method, "blockquote")) {
    return wrap("<blockquote>\n", body, "</blockquote>\n");
  }
  if (is(method, "heading")) {
    return paired(concat(str("h"), zxv_to_string(field(t, "depth"))), str(""), body,
                  true);
  }
  if (is(method, "paragraph")) {
    return wrap("<p>", body, "</p>\n");
  }
  if (is(method, "listitem")) {
    int first = 0;
    while (first < length(children) &&
           is(field(at(children, first), "type"), "space")) {
      first++;
    }
    return wrap(standard && first < length(children) &&
                        !is(field(at(children, first), "type"), "text") &&
                        !is(field(at(children, first), "type"), "checkbox")
                    ? "<li>\n"
                    : "<li>",
                body, "</li>\n");
  }
  if (is(method, "tablecell")) {
    return paired(str(flag(t, "header") ? "th" : "td"),
                  flag(t, "align") ? wrap(" align=\"", field(t, "align"), "\"")
                                   : str(""),
                  body, true);
  }
  if (is(method, "strong") || is(method, "em") || is(method, "del")) {
    return paired(method, str(""), body, false);
  }
  if (!flag(options, "silent")) {
    zxv_throw(wrap("Token with \"", method, "\" type was not found."));
  }
  return str("");
}

static Value renderOne(Value options, Value method, Value t, int mode) {
  Value extensions = field(options, "extensions");
  if (zxv_is_array(extensions)) {
    for (int i = length(extensions) - 1; i >= 0; i--) {
      Value ext = at(extensions, i);
      if (equal(field(ext, "name"), method) && flag(ext, "renderer")) {
        Value value = zxv_call1(field(ext, "renderer"), t);
        if (!equal(value, boolean(false))) {
          return truth(value) ? value : str("");
        }
      }
    }
  }
  Value renderer = field(options, "renderer");
  if (!mode && truth(renderer)) {
    Value fn = zxv_get(renderer, is(method, "escape") ? str("text") : method);
    if (truth(fn)) {
      Value result = zxv_call1(fn, t);
      if (!equal(result, boolean(false))) {
        return truth(result) ? result : str("");
      }
    }
  }
  return renderBuiltin(options, method, t, mode);
}

static Value render(Value options, Value tokens, int mode) {
  Value parts = array();
  for (int i = 0; i < length(tokens); i++) {
    Value t = at(tokens, i);
    Value kind = field(t, "type");
    bool block = is(kind, "list") || is(kind, "blockquote") || is(kind, "code") ||
                 is(kind, "heading") || is(kind, "hr") || is(kind, "paragraph") ||
                 is(kind, "table");
    if (!mode && flag(options, "standard") && i &&
        is(field(at(tokens, i - 1), "type"), "text") && block) {
      push(parts, str("\n"));
    }
    push(parts, renderOne(options, field(t, "type"), t, mode));
  }
  return join(parts);
}
