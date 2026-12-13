/* A document remembers its last parse. Each top-level block is a function of
 * the source from its first character to the first non-blank line after the
 * next blank line, of the link definitions and of an <a> left open by earlier
 * blocks. An edit re-lexes the blocks whose source range it reaches, reads
 * inline text again only where definitions or the open <a> changed, and
 * renders only those blocks. The result always equals a whole parse. */

/* Option callbacks may keep state between calls and observe every token. */
static bool plainOptions(Value options) {
  return !flag(options, "extensions") && !flag(options, "tokenizer") &&
         !flag(options, "renderer") && !flag(options, "hooks") &&
         !flag(options, "walkTokens");
}

/* The built-in rules read no other options. */
static int dialectKey(Value options) {
  bool extended = gfm(options);
  return (extended ? 1 : 0) + (extended && flag(options, "breaks") ? 2 : 0) +
         (flag(options, "pedantic") ? 4 : 0);
}

static int sharedPrefix(Value a, Value b) {
  int limit = length(a) < length(b) ? length(a) : length(b), count = 0;
  for (int step = 4096; step; step /= 16) {
    while (count + step <= limit &&
           equal(slice(a, count, count + step), slice(b, count, count + step))) {
      count += step;
    }
  }
  return count;
}

static int sharedSuffix(Value a, Value b, int prefix) {
  int endA = length(a), endB = length(b);
  int limit = (endA < endB ? endA : endB) - prefix, count = 0;
  for (int step = 4096; step; step /= 16) {
    while (count + step <= limit &&
           equal(slice(a, endA - count - step, endA - count),
                 slice(b, endB - count - step, endB - count))) {
      count += step;
    }
  }
  return count;
}

static int newlineBefore(Value s, int from) {
  if (from < 0) {
    return -1;
  }
  return (int)zxv_as_number(zxv_method2(s, "lastIndexOf", str("\n"), num(from)));
}

/* Start of the last blank line directly followed by a non-blank line that
 * ends, newline included, before `limit`. Blocks ending at or before that
 * offset read nothing from `limit` on: every block rule stops at the first
 * non-blank line after a blank line, or runs to the end of the source. */
static int settledBefore(Value s, int limit) {
  int newline = limit - 2;
  while (newline > 0) {
    newline = newlineBefore(s, newline);
    if (newline <= 0) {
      break;
    }
    int start = newlineBefore(s, newline - 1) + 1;
    if (start > 0 && skip(s, start) < newline) {
      int above = newlineBefore(s, start - 2) + 1;
      if (skip(s, above) == start - 1) {
        return above;
      }
    }
    newline = start - 1;
  }
  return -1;
}

static int blockEnd(Value blocks, int index) {
  return index < 0 ? 0 : (int)zxv_as_number(field(at(blocks, index), "end"));
}

static int settledBlocks(Value blocks, int offset) {
  int low = 0, high = length(blocks);
  while (low < high) {
    int middle = (low + high) / 2;
    if (blockEnd(blocks, middle) <= offset) {
      low = middle + 1;
    } else {
      high = middle;
    }
  }
  return low;
}

static void removeItems(Value list, int from, int count) {
  if (count > 0) {
    zxv_method2(list, "splice", num(from), num(count));
  }
}

static void insertItem(Value list, int index, Value item) {
  zxv_method3(list, "splice", num(index), num(0), item);
}

/* Block rules may place tokens, such as a task checkbox, in a child list
 * before its inline text is read. Reading the text again keeps them. */
static Value seededQueue(Value queue) {
  for (int i = 0; i < length(queue); i++) {
    Value item = at(queue, i);
    set(item, "seeded", num(length(field(item, "tokens"))));
  }
  return queue;
}

/* Lex the blocks from old block `first` on until the lexer stands on an old
 * block start inside the unchanged tail; the old blocks after it follow from
 * equal remaining source. Returns the first old block kept after the edit. */
static int lexChanged(Value document, Value text, int first, int unchanged,
                      Value fresh) {
  Value lexer = field(document, "lexer"), blocks = field(document, "blocks"),
        tokens = array();
  int count = length(blocks), size = length(text);
  int shift = size - length(field(document, "text")), resume = first;
  for (int cursor = blockEnd(blocks, first - 1); cursor < size;) {
    if (cursor >= size - unchanged) {
      while (resume < count && blockEnd(blocks, resume - 1) < cursor - shift) {
        resume++;
      }
      if (resume > 0 && resume < count &&
          blockEnd(blocks, resume - 1) == cursor - shift) {
        return resume;
      }
    }
    Value definitions = zxv_object();
    set(lexer, "inlineQueue", array());
    set(field(lexer, "tokens"), "links", definitions);
    Value t = blockAt(lexer, tail(text, cursor), tokens, true);
    cursor += length(field(t, "raw"));
    if (trailingNewline(tokens, t)) {
      set(at(fresh, length(fresh) - 1), "end", num(cursor));
      continue;
    }
    if (first && !length(tokens) && is(field(t, "type"), "space") &&
        length(field(t, "raw")) == 1) {
      return -1;
    }
    define(definitions, t);
    push(tokens, t);
    push(fresh, record("token", t, "end", num(cursor), "queue",
                       seededQueue(field(lexer, "inlineQueue")), "definitions",
                       length(zxv_keys(definitions)) ? definitions : zxv_null(),
                       "brackets", boolean(find(field(t, "raw"), 0, "[") >= 0)));
  }
  return count;
}

static bool definesLinks(Value blocks, int from, int to) {
  for (int i = from; i < to; i++) {
    if (flag(at(blocks, i), "definitions")) {
      return true;
    }
  }
  return false;
}

static Value collectLinks(Value blocks) {
  Value links = zxv_object();
  for (int i = 0; i < length(blocks); i++) {
    Value definitions = field(at(blocks, i), "definitions");
    if (!truth(definitions)) {
      continue;
    }
    Value keys = zxv_keys(definitions);
    for (int k = 0; k < length(keys); k++) {
      Value key = at(keys, k);
      if (!truth(zxv_get(links, key))) {
        zxv_set(links, key, zxv_get(definitions, key));
      }
    }
  }
  return links;
}

static bool sameLinks(Value a, Value b) {
  Value keys = zxv_keys(a);
  if (length(keys) != length(zxv_keys(b))) {
    return false;
  }
  for (int i = 0; i < length(keys); i++) {
    Value left = zxv_get(a, at(keys, i)), right = zxv_get(b, at(keys, i));
    if (!truth(right) || !equal(field(left, "href"), field(right, "href")) ||
        !equal(field(left, "title"), field(right, "title"))) {
      return false;
    }
  }
  return true;
}

/* Read a block's inline text in queue order, as the lexer does for a whole
 * source. Returns whether the block leaves an <a> open. */
static bool inlineBlock(Value lexer, Value block, bool open) {
  Value state = field(lexer, "state"), queue = field(block, "queue");
  set(state, "inLink", boolean(open));
  for (int i = 0; i < length(queue); i++) {
    Value item = at(queue, i), tokens = field(item, "tokens");
    int seeded = (int)zxv_as_number(field(item, "seeded"));
    removeItems(tokens, seeded, length(tokens) - seeded);
    set(state, "inRawBlock", boolean(false));
    inlineTokens(lexer, field(item, "src"), tokens);
  }
  set(block, "before", boolean(open));
  set(block, "after", field(state, "inLink"));
  return flag(state, "inLink");
}

static Value updateDocument(Value document, Value options, Value text) {
  Value old = field(document, "text"), blocks = field(document, "blocks"),
        parts = field(document, "parts"), lexer = field(document, "lexer");
  int prefix = sharedPrefix(old, text), suffix = sharedSuffix(old, text, prefix);
  int first = settledBlocks(blocks, settledBefore(old, prefix)), resume = -1;
  Value fresh = array();
  while (resume < 0) {
    fresh = array();
    resume = lexChanged(document, text, first, suffix, fresh);
    first -= resume < 0;
  }

  bool defined =
      definesLinks(blocks, first, resume) || definesLinks(fresh, 0, length(fresh));
  int shift = length(text) - length(old), added = length(fresh);
  removeItems(blocks, first, resume - first);
  removeItems(parts, first, resume - first);
  for (int i = 0; i < added; i++) {
    insertItem(blocks, first + i, at(fresh, i));
    insertItem(parts, first + i, missing());
  }
  int count = length(blocks);
  for (int i = first + added; shift && i < count; i++) {
    set(at(blocks, i), "end", num(blockEnd(blocks, i) + shift));
  }

  bool relinked = false;
  if (defined) {
    Value links = collectLinks(blocks);
    relinked = !sameLinks(links, field(document, "links"));
    set(document, "links", links);
  }
  set(field(lexer, "tokens"), "links", field(document, "links"));

  int start = relinked ? 0 : first, changed = 0;
  bool open = start && flag(at(blocks, start - 1), "after");
  for (int i = start; i < count; i++) {
    Value block = at(blocks, i);
    if (equal(field(block, "before"), boolean(open)) &&
        !(relinked && flag(block, "brackets"))) {
      if (!relinked && i >= first + added) {
        break;
      }
      open = flag(block, "after");
      continue;
    }
    open = inlineBlock(lexer, block, open);
    Value t = field(block, "token");
    zxv_set(parts, num(i), renderOne(options, field(t, "type"), t, 0));
    changed++;
  }

  set(document, "text", text);
  set(document, "html", join(parts));
  set(document, "kept", num(count - changed));
  return field(document, "html");
}

static void resetDocument(Value document, Value options) {
  set(document, "lexer", createLexer(options));
  set(document, "dialect", num(dialectKey(options)));
  set(document, "text", str(""));
  set(document, "blocks", array());
  set(document, "parts", array());
  set(document, "links", zxv_object());
  set(document, "html", str(""));
  set(document, "kept", num(0));
}

static Value effectiveOptions(Value document, Value extra) {
  Value options = copy(field(field(document, "self"), "defaults"));
  extend(options, extra);
  return options;
}

/* The instance answers what a document cannot keep: other input types,
 * option callbacks and an async default the call tries to turn off. */
static bool keepsParse(Value self, Value source, Value extra, Value options) {
  bool refused = flag(field(self, "defaults"), "async") &&
                 equal(field(extra, "async"), boolean(false));
  return zxv_is_string(source) && plainOptions(options) && !refused;
}

/* The saved state is unusable while an update runs, so a failed update
 * starts the next parse from an empty document. */
static Value refreshDocument(Value context, Value args) {
  Value document = at(context, 0), options = at(context, 1), text = at(context, 2);
  Value key = num(dialectKey(options));
  if (!equal(field(document, "dialect"), key)) {
    resetDocument(document, options);
  }
  if (equal(text, field(document, "text"))) {
    set(document, "kept", num(length(field(document, "blocks"))));
    return field(document, "html");
  }
  set(document, "dialect", num(-1));
  Value html = updateDocument(document, options, text);
  set(document, "dialect", key);
  return html;
}

static Value parseDocument(Value document, Value args) {
  Value self = field(document, "self"), source = at(args, 0), extra = at(args, 1);
  Value options = effectiveOptions(document, extra);
  if (!keepsParse(self, source, extra, options)) {
    return zxv_call2(field(self, "parse"), source, extra);
  }
  Value text = normalize(source);
  if (flag(options, "pedantic")) {
    text = replace(text, "\t", "    ");
  }
  Value refresh = zxv_bind(refreshDocument, zxv_list(document, options, text));
  if (flag(options, "async")) {
    Value promise = zxv_method1(zxv_promise_resolve(text), "then", refresh);
    return zxv_method1(promise, "catch", zxv_bind(onError, options));
  }
  Value result = zxv_protect(refresh);
  return truth(at(result, 0)) ? at(result, 1)
                              : onError(options, zxv_list(at(result, 1)));
}

/* Inline text has no independent parts; only an unchanged source is reused. */
static Value parseDocumentInline(Value document, Value args) {
  Value self = field(document, "self"), source = at(args, 0), extra = at(args, 1);
  Value options = effectiveOptions(document, extra);
  bool plain = keepsParse(self, source, extra, options) && !flag(options, "async");
  Value key = num(dialectKey(options));
  if (plain && equal(source, field(document, "inlineSource")) &&
      equal(key, field(document, "inlineDialect"))) {
    return field(document, "inlineHtml");
  }
  Value html = zxv_call2(field(self, "parseInline"), source, extra);
  if (plain) {
    set(document, "inlineSource", source);
    set(document, "inlineDialect", key);
    set(document, "inlineHtml", html);
  }
  return html;
}

static Value documentStats(Value document, Value args) {
  return record("blocks", num(length(field(document, "blocks"))), "reused",
                field(document, "kept"));
}

static Value createDocument(Value self, Value args) {
  Value document =
      record("self", self, "dialect", num(-1), "blocks", array(), "kept", num(0));
  return record("parse", zxv_bind(parseDocument, document), "parseInline",
                zxv_bind(parseDocumentInline, document), "stats",
                zxv_bind(documentStats, document));
}
