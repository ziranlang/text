/* UTF-16 offsets keep raw source slices aligned with the caller's strings. */
static Value inlineTokens(Value lexer, Value s, Value tokens);

static int closingTicks(Value s, int start) {
  ZxMarkdownSource input = formatSource(&s);
  ZxMarkdownCode code;
  return zx_md_code(&input, start, input.length, &code) ? (int)code.raw.end : -1;
}

static int tagEnd(Value s);
static Value autoLink(Value s, bool angle, bool standard);

static int angleEnd(Value s, int i) {
  Value rest = tail(s, i);
  int end = tagEnd(rest);
  if (!end) {
    Value link = autoLink(rest, true, false);
    if (truth(link)) {
      end = length(field(link, "raw"));
    }
  }
  return end ? i + end : 0;
}

static int closingBracket(Value s, int start) {
  int depth = 0;
  for (int i = start + 1; i < length(s); i++) {
    int c = ch(s, i);
    if (c == '\\') {
      i++;
      continue;
    }
    if (c == '`') {
      int end = closingTicks(s, i);
      if (end > 0) {
        i = end - 1;
      }
      continue;
    }
    if (c == '<') {
      int end = angleEnd(s, i);
      if (end) {
        i = end - 1;
        continue;
      }
    }
    if (c == '[') {
      depth++;
    }
    if (c == ']' && !depth--) {
      return i;
    }
  }
  return -1;
}

/* Parse the destination and optional title shared by links and definitions. */
static int destination(Value s, int pos, bool definition, Value result) {
  int i = skip(s, pos);
  if (ch(s, i) == '\n') {
    i = skip(s, i + 1);
  }
  bool angle = ch(s, i) == '<';
  if (angle) {
    i++;
  }
  int a = i, depth = 0;
  for (; i < length(s); i++) {
    int c = ch(s, i);
    if (c == '\\' && punctuationAscii(ch(s, i + 1))) {
      i++;
      continue;
    }
    if (angle) {
      if (c == '>' || c == '\n' || c == '<') {
        break;
      }
    } else {
      if (c <= 32) {
        break;
      }
      if (c == '(') {
        depth++;
      }
      if (c == ')') {
        if (!depth) {
          break;
        }
        depth--;
      }
    }
  }
  if (depth || (definition && !angle && i == a) || (angle && ch(s, i) != '>')) {
    return -1;
  }
  set(result, "href", unescape(slice(s, a, i)));
  if (angle) {
    i++;
  }
  int end = skip(s, i);
  int q = end;
  if (ch(s, q) == '\n') {
    q = skip(s, q + 1);
  }
  if (q > i && oneof(ch(s, q), "\"'(")) {
    int quote = ch(s, q) == '(' ? ')' : ch(s, q);
    int begin = ++q;
    while (q < length(s) && ch(s, q) != quote) {
      if (ch(s, q) == '\n' && ch(s, skip(s, q + 1)) == '\n') {
        break;
      }
      if (ch(s, q) == '\\') {
        q++;
      }
      q++;
    }
    if (ch(s, q) == quote) {
      int after = skip(s, q + 1);
      if (!definition || after == length(s) || ch(s, after) == '\n') {
        set(result, "title", unescape(slice(s, begin, q)));
        end = after;
      }
    }
  }
  if (definition) {
    return end == length(s) || ch(s, end) == '\n' ? end : -1;
  }
  if (ch(s, end) == '\n') {
    end = skip(s, end + 1);
  }
  return ch(s, end) == ')' ? end + 1 : -1;
}

static Value linkToken(Value lexer, Value s, Value links, bool reference) {
  bool image = ch(s, 0) == '!';
  int start = image ? 1 : 0;
  if (ch(s, start) != '[') {
    return missing();
  }
  int close = closingBracket(s, start);
  if (close < 0 && reference) {
    // A shortcut reference may stop at a bracket inside unmatched backticks.
    int end = find(s, start + 1, "]");
    if (end > start + 1 && find(slice(s, start + 1, end), 0, "`") >= 0) {
      Value first = slice(s, 0, 1);
      return textToken("text", first, first);
    }
  }
  if (close < 0) {
    return missing();
  }
  Value content = slice(s, start + 1, close);
  int end = close + 1;
  Value info = zxv_object();
  if (reference) {
    Value key = content;
    if (ch(s, end) == '[') {
      int right = closingBracket(s, end);
      if (right >= 0) {
        if (right > end + 1) {
          key = slice(s, end + 1, right);
        }
        end = right + 1;
      }
    }
    info = zxv_get(links, label(key));
    if (!truth(info) || !zxv_is_string(field(info, "href"))) {
      if (!truth(trim(content)) || find(content, 0, "[") >= 0) {
        return missing();
      }
      Value first = slice(s, 0, 1);
      return textToken("text", first, first);
    }
  } else {
    if (ch(s, end) != '(') {
      return missing();
    }
    end = destination(s, end + 1, false, info);
    if (end < 0) {
      return missing();
    }
  }
  Value state = field(lexer, "state"), outer = field(state, "inLink"),
        emitted = field(state, "linkEmitted"), raw = field(state, "inRawBlock");
  set(state, "inLink", boolean(true));
  set(state, "linkEmitted", boolean(false));
  Value text = flag(field(lexer, "options"), "sourcePositions")
                   ? content
                   : replace(replace(content, "\\[", "["), "\\]", "]");
  Value children = inlineTokens(lexer, text, array());
  bool nested = flag(state, "linkEmitted");
  set(state, "inLink", outer);
  set(state, "linkEmitted", emitted);
  if (!image && nested) {
    set(state, "inRawBlock", raw);
    return missing();
  }
  if (!image) {
    set(state, "linkEmitted", boolean(true));
  }
  Value t = textToken(image ? "image" : "link", slice(s, 0, end), text);
  set(t, "href", field(info, "href"));
  set(t, "title", flag(info, "title") ? field(info, "title") : zxv_null());
  set(t, "tokens", children);
  return t;
}

static int emailEnd(Value s, bool angle) {
  int i = 0;
  while (word(ch(s, i)) || oneof(ch(s, i), angle ? ".!#$%&'*+/=?^`{|}~-" : ".+-")) {
    i++;
  }
  if (!i || ch(s, i) != '@') {
    return 0;
  }
  int parts = 0;
  do {
    i++;
    if (!letter(ch(s, i)) && !digit(ch(s, i))) {
      return 0;
    }
    while (letter(ch(s, i)) || digit(ch(s, i)) || ch(s, i) == '-') {
      i++;
    }
    if (ch(s, i - 1) == '-') {
      return 0;
    }
    parts++;
  } while (ch(s, i) == '.' && (letter(ch(s, i + 1)) || digit(ch(s, i + 1))));
  return angle || parts >= 2 ? i : 0;
}

static Value autoLink(Value s, bool angle, bool standard) {
  Value body = angle ? tail(s, 1) : s;
  int end = 0;
  bool email = false, www = false;
  if (angle) {
    if (ch(s, 0) != '<') {
      return missing();
    }
    int colon = 0;
    while (letter(ch(body, colon)) || digit(ch(body, colon)) ||
           oneof(ch(body, colon), "+.-")) {
      colon++;
    }
    if (letter(ch(body, 0)) && colon >= 2 && colon <= 32 && ch(body, colon) == ':') {
      end = colon + 1;
      while (!white(ch(body, end)) && !oneof(ch(body, end), "<>")) {
        end++;
      }
    } else {
      end = emailEnd(body, true);
      email = true;
    }
    if (!end || ch(body, end) != '>') {
      return missing();
    }
  } else {
    Value prefix = lower(slice(body, 0, 8));
    bool mail = standard && starts(prefix, 0, "mailto:"),
         xmpp = standard && starts(prefix, 0, "xmpp:");
    if (mail || xmpp) {
      int offset = mail ? 7 : 5;
      end = emailEnd(tail(body, offset), false);
      if (!end || ch(body, offset + end) == '_') {
        return missing();
      }
      end += offset;
      if (xmpp && ch(body, end) == '/') {
        end++;
        while (word(ch(body, end)) || oneof(ch(body, end), "@.-")) {
          end++;
        }
      }
      Value text = slice(body, 0, end), t = textToken("link", text, text);
      set(t, "href", text);
      set(t, "autolink", boolean(true));
      set(t, "tokens", zxv_list(textToken("text", text, text)));
      return t;
    }
    www = starts(prefix, 0, "www.");
    if (www || starts(prefix, 0, "http://") || starts(prefix, 0, "https://") ||
        starts(prefix, 0, "ftp://")) {
      int host = www ? 4 : find(body, 0, "//") + 2;
      if (!word(ch(body, host)) && ch(body, host) != '-') {
        return missing();
      }
      int depth = 0;
      while (!white(ch(body, end)) && ch(body, end) != '<') {
        if (ch(body, end) == '(') {
          depth++;
        }
        if (!standard && ch(body, end) == ')' && !depth--) {
          break;
        }
        end++;
      }
      if (standard) {
        int opens = 0, closes = 0;
        for (int j = 0; j < end; j++) {
          if (ch(body, j) == '(') {
            opens++;
          }
          if (ch(body, j) == ')') {
            closes++;
          }
        }
        while (end && ch(body, end - 1) == ')' && closes > opens) {
          end--;
          closes--;
        }
        if (ch(body, end - 1) == ';') {
          int j = end - 2;
          while (letter(ch(body, j))) {
            j--;
          }
          if (ch(body, j) == '&' && j < end - 2) {
            end = j;
          }
        }
      }
      while (end && oneof(ch(body, end - 1), "?!.,:;*_~'\">")) {
        end--;
      }
    } else {
      end = emailEnd(body, false);
      if (standard && ch(body, end) == '_') {
        end = 0;
      }
      email = true;
    }
    if (!end) {
      return missing();
    }
  }
  Value text = slice(body, 0, end);
  Value href = email ? concat(str("mailto:"), text)
               : www ? concat(str("http://"), text)
                     : text;
  Value t = textToken("link", slice(s, 0, end + (angle ? 2 : 0)), text);
  set(t, "href", href);
  set(t, "autolink", boolean(true));
  set(t, "tokens", zxv_list(textToken("text", text, text)));
  return t;
}

static int tagEnd(Value s) {
  if (ch(s, 0) != '<') {
    return 0;
  }
  const char *terminator = starts(s, 0, "<!--")        ? "-->"
                           : starts(s, 0, "<?")        ? "?>"
                           : starts(s, 0, "<![CDATA[") ? "]]>"
                                                       : NULL;
  if (terminator) {
    int end = find(s, 2, terminator);
    return end < 0 ? 0 : end + (int)strlen(terminator);
  }
  int i = oneof(ch(s, 1), "/!") ? 2 : 1;
  if (!letter(ch(s, i))) {
    return 0;
  }
  while (letter(ch(s, i)) || digit(ch(s, i)) || ch(s, i) == '-') {
    i++;
  }
  if (!white(ch(s, i)) && !oneof(ch(s, i), ">/")) {
    return 0;
  }
  if (ch(s, 1) == '/') {
    i = skip(s, i);
    return ch(s, i) == '>' ? i + 1 : 0;
  }
  if (ch(s, 1) != '!') {
    while (i < length(s)) {
      int a = i;
      while (i < length(s) && white(ch(s, i))) {
        i++;
      }
      if (ch(s, i) == '>') {
        return i + 1;
      }
      if (starts(s, i, "/>")) {
        return i + 2;
      }
      if (a == i || (!letter(ch(s, i)) && !oneof(ch(s, i), "_:"))) {
        return 0;
      }
      i++;
      while (word(ch(s, i)) || oneof(ch(s, i), ".:-")) {
        i++;
      }
      int equals = i;
      while (equals < length(s) && white(ch(s, equals))) {
        equals++;
      }
      if (ch(s, equals) != '=') {
        continue;
      }
      i = equals + 1;
      while (i < length(s) && white(ch(s, i))) {
        i++;
      }
      if (oneof(ch(s, i), "\"'")) {
        int quote = ch(s, i++);
        while (i < length(s) && ch(s, i) != quote) {
          i++;
        }
        if (i >= length(s)) {
          return 0;
        }
        i++;
      } else {
        int begin = i;
        while (!white(ch(s, i)) && !oneof(ch(s, i), "\"'=<>`")) {
          i++;
        }
        if (i == begin) {
          return 0;
        }
      }
    }
    return 0;
  }
  int quote = 0;
  for (; i < length(s); i++) {
    int c = ch(s, i);
    if (quote) {
      if (c == quote) {
        quote = 0;
      }
      continue;
    }
    if (c == '<') {
      return 0;
    }
    if (c == '>') {
      return i + 1;
    }
    if (oneof(c, "\"'")) {
      quote = c;
    }
  }
  return 0;
}

static Value tagToken(Value lexer, Value s) {
  int end = tagEnd(s);
  Value options = field(lexer, "options");
  if (end && flag(options, "standard") && gfm(options) && starts(s, 0, "<!--")) {
    Value content = slice(s, 4, end - 3);
    if (ch(s, 4) == '>' || starts(s, 4, "->") || find(content, 0, "--") >= 0 ||
        ch(content, length(content) - 1) == '-') {
      end = 0;
    }
  }
  if (!end) {
    return missing();
  }
  bool closing = ch(s, 1) == '/';
  int a = closing ? 2 : 1;
  int b = a;
  while (letter(ch(s, b))) {
    b++;
  }
  Value name = lower(slice(s, a, b)), raw = slice(s, 0, end),
        state = field(lexer, "state");
  if (is(name, "a") && (closing || ch(s, b) == ' ')) {
    set(state, "inLink", boolean(!closing));
  }
  if (is(name, "pre") || is(name, "code") || is(name, "kbd") || is(name, "script")) {
    set(state, "inRawBlock", boolean(!closing));
  }
  return record("type", str("html"), "block", boolean(false), "raw", raw, "text", raw,
                "inLink", field(state, "inLink"), "inRawBlock",
                field(state, "inRawBlock"));
}

static bool leftFlank(int before, int after) {
  return !white(after) && (!punct(after) || white(before) || punct(before));
}

/* Balance delimiter runs, skipping complete code spans and link destinations.
 * A run can close an inner pair and still have characters for the outer one. */
static Value emphasis(Value lexer, Value s, Value mask, int previous) {
  int marker = ch(s, 0), open = repeat(mask, 0, marker);
  if (!open) {
    return missing();
  }
  int after = scalarAt(mask, open);
  bool strike = marker == '~';
  if ((strike && open > 2) || !leftFlank(previous, after) ||
      (marker == '_' && leftFlank(after, previous) && !punct(previous))) {
    return missing();
  }
  int balance = open, mid = 0;
  bool openerCloses = leftFlank(after, previous);
  for (int i = open; i < length(mask); i++) {
    int c = ch(mask, i);
    if (c == '\\') {
      i++;
      continue;
    }
    if (c == '`') {
      int end = closingTicks(mask, i);
      if (end > 0) {
        i = end - 1;
      }
      continue;
    }
    if (c == '<') {
      int end = angleEnd(mask, i);
      if (end) {
        i = end - 1;
        continue;
      }
    }
    if (c == '[') {
      int r = closingBracket(mask, i);
      if (r >= 0) {
        int last = r;
        Value key = slice(mask, i + 1, r);
        if (ch(mask, r + 1) == '[') {
          int close = closingBracket(mask, r + 1);
          if (close > r + 1) {
            last = close;
            if (close > r + 2) {
              key = slice(mask, r + 2, close);
            }
          }
        }
        if (truth(zxv_get(field(field(lexer, "tokens"), "links"), label(key)))) {
          i = last;
          continue;
        }
      }
      if (r >= 0 && ch(mask, r + 1) == '(') {
        int end = destination(mask, r + 2, false, zxv_object());
        if (end > 0) {
          i = end - 1;
          continue;
        }
      }
    }
    if (c != marker) {
      if (oneof(c, "*_") && ch(mask, i + 1) == c) {
        int close = find(mask, i + 2, c == '*' ? "**" : "__");
        if (close > i + 2 && leftFlank(ch(mask, i - 1), ch(mask, i + 2)) &&
            leftFlank(ch(mask, close + 2), ch(mask, close - 1))) {
          i = close + 1;
        }
      }
      continue;
    }
    int end = repeat(mask, i, marker), width = end - i, before = scalarAt(mask, i - 1),
        next = scalarAt(mask, end);
    bool left = leftFlank(before, next), right = leftFlank(next, before);
    bool canOpen = left && (marker != '_' || !right || punct(before));
    bool canClose = right && (marker != '_' || !left || punct(next));
    if (strike && width != open) {
      i = end - 1;
      continue;
    }
    if (canClose) {
      if (!strike && (canOpen || (openerCloses && width > balance - open)) &&
          (open + width) % 3 == 0 && open % 3) {
        mid += width;
        i = end - 1;
        continue;
      }
      balance -= width;
      if (balance <= 0) {
        if (balance + mid < 0) {
          end += balance + mid;
        }
        int count = end - i < open ? end - i : open;
        int used = strike ? open : count % 2 ? 1 : 2;
        Value text = slice(s, used, end - used), t = textToken(strike      ? "del"
                                                               : used == 1 ? "em"
                                                                           : "strong",
                                                               slice(s, 0, end), text);
        set(t, "tokens", inlineTokens(lexer, text, array()));
        return t;
      }
    } else if (canOpen) {
      balance += width;
    }
    i = end - 1;
  }
  return missing();
}

static bool urlStart(Value s, int i) {
  int c = ch(s, i);
  if (!(word(c) || oneof(c, ".+-")) || word(ch(s, i - 1))) {
    return false;
  }
  if (oneof(c, "hHfFwW")) {
    Value p = lower(slice(s, i, i + 8));
    if (starts(p, 0, "http://") || starts(p, 0, "https://") || starts(p, 0, "www.") ||
        starts(p, 0, "ftp://")) {
      return true;
    }
  }
  int j = i;
  while (word(ch(s, j)) || oneof(ch(s, j), ".+-")) {
    j++;
  }
  return ch(s, j) == '@';
}

static bool specUrlStart(Value s, int i, int previous) {
  if (!white(previous) && !oneof(previous, "*_~(")) {
    return false;
  }
  Value prefix = lower(slice(s, i, i + 7));
  return starts(prefix, 0, "mailto:") || starts(prefix, 0, "xmpp:") || urlStart(s, i);
}

static int breakEnd(Value s, int i, bool breaks) {
  int e = ch(s, i) == '\\' ? i + 1 : repeat(s, i, ' ');
  if (ch(s, e) != '\n' || (!breaks && e - i < 2 && ch(s, i) != '\\')) {
    return 0;
  }
  int next = e + 1;
  while (next < length(s) && white(ch(s, next))) {
    next++;
  }
  return next < length(s) ? skip(s, e + 1) : 0;
}

static Value inlineText(Value lexer, Value s) {
  Value state = field(lexer, "state"), options = field(lexer, "options");
  bool extended = gfm(options), breaks = extended && flag(options, "breaks");
  int end = ch(s, 0) == '`' ? repeat(s, 0, '`') : 1;
  for (; end < length(s); end++) {
    int c = ch(s, end);
    if (oneof(c, "\\<![*_`") || (extended && c == '~') ||
        ((c == ' ' || c == '\n') && breakEnd(s, end, breaks)) ||
        (extended && !flag(state, "inLink") &&
         (flag(options, "standard")
              ? flag(options, "autolinks") && specUrlStart(s, end, ch(s, end - 1))
              : urlStart(s, end)))) {
      break;
    }
  }
  Value raw = slice(s, 0, end);
  bool escaped = flag(state, "inRawBlock");
  Value text = raw;
  if (!escaped && flag(options, "standard")) {
    Value parts = array();
    int start = 0;
    for (int i = 0; i < length(raw); i++) {
      if (ch(raw, i) != '\n') {
        continue;
      }
      int end = i;
      while (end > start && blank(ch(raw, end - 1))) {
        end--;
      }
      push(parts, slice(raw, start, end));
      push(parts, str("\n"));
      start = skip(raw, i + 1);
      i = start - 1;
    }
    push(parts, tail(raw, start));
    text = specReferences(join(parts));
  } else if (!escaped) {
    text = numericReferences(raw);
  }
  Value t = textToken("text", raw, text);
  set(t, "escaped", boolean(escaped));
  return t;
}

static const char *const inlineNames[] = {
    "escape", "tag", "link",     "reflink", "emStrong",  "codespan",
    "br",     "del", "autolink", "url",     "inlineText"};

static Value inlineRule(Value lexer, int rule, Value s, Value mask, int previous,
                        Value links) {
  int c = ch(s, 0);
  Value options = field(lexer, "options");
  switch (rule) {
  case 0:
    if (c == '\\' && punctuationAscii(ch(s, 1))) {
      return textToken("escape", slice(s, 0, 2), slice(s, 1, 2));
    }
    break;
  case 1:
    if (c == '<') {
      return tagToken(lexer, s);
    }
    break;
  case 2:
  case 3:
    if (c == '[' || c == '!') {
      return linkToken(lexer, s, links, rule == 3);
    }
    break;
  case 4:
    if (c == '*' || c == '_') {
      return emphasis(lexer, s, mask, previous);
    }
    break;
  case 5:
    if (c == '`') {
      int end = closingTicks(s, 0), width = repeat(s, 0, '`');
      if (end < 0) {
        break;
      }
      Value text = replace(slice(s, width, end - width), "\n", " ");
      int n = length(text);
      if (ch(text, 0) == ' ' && ch(text, n - 1) == ' ' && repeat(text, 0, ' ') < n) {
        text = slice(text, 1, n - 1);
      }
      return textToken("codespan", slice(s, 0, end), text);
    }
    break;
  case 6: {
    int end = breakEnd(s, 0, gfm(options) && flag(options, "breaks"));
    if (end) {
      return token("br", slice(s, 0, end));
    }
  } break;
  case 7:
    if (c == '~' && gfm(options)) {
      return emphasis(lexer, s, mask, previous);
    }
    break;
  case 8:
    if (c == '<') {
      return autoLink(s, true, flag(options, "standard"));
    }
    break;
  case 9:
    if (gfm(options) && (!flag(options, "standard") || flag(options, "autolinks")) &&
        !flag(field(lexer, "state"), "inLink") &&
        (flag(options, "standard") ? specUrlStart(s, 0, previous) : urlStart(s, 0))) {
      return autoLink(s, false, flag(options, "standard"));
    }
    break;
  case 10:
    return inlineText(lexer, s);
  }
  return missing();
}

static Value inlineTokens(Value lexer, Value s, Value tokens) {
  Value options = field(lexer, "options"),
        links = field(field(lexer, "tokens"), "links"),
        mask = hook(options, "emStrongMask", s);
  Value custom = field(options, "tokenizer");
  for (int i = 0; i < length(s);) {
    Value rest = tail(s, i);
    Value t = customToken(lexer, false, rest, tokens);
    for (int rule = 0; rule < 11 && !truth(t); rule++) {
      if (rule == 10) {
        rest = beforeExtension(options, false, rest);
      }
      int prior = i - 1;
      if (rule == 4) {
        while (prior >= 0 && ch(s, prior) == ch(s, i)) {
          prior--;
        }
      }
      Value fn = field(custom, inlineNames[rule]);
      Value masked = (rule == 4 || rule == 7) ? tail(mask, i) : rest;
      if (truth(fn)) {
        t = zxv_call3(fn, rest, rule == 3 ? links : masked,
                      prior >= 0 ? slice(s, prior, prior + 1) : str(""));
        if (!equal(t, boolean(false))) {
          continue;
        }
      }
      t = inlineRule(lexer, rule, rest, masked, scalarAt(s, prior), links);
    }
    advance(t);
    i += length(field(t, "raw"));
    Value prev = length(tokens) ? at(tokens, length(tokens) - 1) : missing();
    if (is(field(t, "type"), "text") && is(field(prev, "type"), "text")) {
      set(prev, "raw", concat(field(prev, "raw"), field(t, "raw")));
      set(prev, "text", concat(field(prev, "text"), field(t, "text")));
    } else {
      push(tokens, t);
    }
  }
  return tokens;
}
