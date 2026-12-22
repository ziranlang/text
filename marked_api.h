#include "marked_rules.h"

static Value grammar, otherRules, constructors;

static Value noMatch(Value context, Value args) {
  return zxv_null();
}

/* The bounded reference search expands past the compiled-pattern size of
 * some ZX targets. Scan bracket pairs directly, preserving global lastIndex. */
static Value searchReference(Value rule, Value input) {
  int start = (int)zxv_as_number(field(rule, "lastIndex"));
  for (int i = start; i < length(input); i++) {
    int a = i + (ch(input, i) == '!');
    if (ch(input, a) != '[') {
      continue;
    }
    int end = closingBracket(input, a);
    if (end < 0) {
      continue;
    }
    Value text = slice(input, a + 1, end);
    int b = end + 1;
    int close = ch(input, b) == '[' ? closingBracket(input, b) : -1;
    Value matches = missing();
    if (close > b + 1 && close - b <= 1000 && truth(trim(slice(input, b + 1, close)))) {
      matches = zxv_list(slice(input, i, close + 1), text, slice(input, b + 1, close),
                         missing());
      b = close + 1;
    } else {
      if (close == b + 1) {
        b = close + 1;
      }
      if (ch(input, b) == '(' || !truth(trim(text)) || length(text) > 999) {
        continue;
      }
      matches = zxv_list(slice(input, i, b), missing(), missing(), text);
    }
    set(rule, "lastIndex", num(b));
    set(matches, "input", input);
    set(matches, "index", num(i));
    return matches;
  }
  set(rule, "lastIndex", num(0));
  return zxv_null();
}

/* Rule inspection is independent of parsing. Compile a public expression
 * only on its first exec/test call, so loading the parser works on pure ZX. */
static Value matchRule(Value context, Value args) {
  Value rule = at(context, 0), input = at(args, 0), matches;
  if (flag(rule, "bounded")) {
    matches = searchReference(rule, input);
  } else {
    Value pattern = field(rule, "compiled");
    if (!truth(pattern)) {
      pattern = zxv_call1(zxv_import("ziran/javascript/regexp.c", "newRegExp"),
                          zxv_list(field(rule, "source"), field(rule, "flags")));
      set(rule, "compiled", pattern);
    }
    set(pattern, "lastIndex", field(rule, "lastIndex"));
    matches = zxv_method1(pattern, "exec", input);
    set(rule, "lastIndex", field(pattern, "lastIndex"));
  }
  return truth(at(context, 1)) ? boolean(truth(matches)) : matches;
}

static Value publicPattern(Value source, Value flags, bool bounded) {
  Value rule = record("source", source, "flags", flags, "lastIndex", num(0), "bounded",
                      boolean(bounded));
  set(rule, "exec", zxv_bind(matchRule, zxv_list(rule, boolean(false))));
  set(rule, "test", zxv_bind(matchRule, zxv_list(rule, boolean(true))));
  return rule;
}

static Value parameterizedRule(Value context, Value args) {
  Value argument = at(args, 0);
  if (!truth(at(context, 3))) {
    int indent = (int)zxv_as_number(argument) - 1;
    argument = num(indent < 0 ? 0 : indent > 3 ? 3 : indent);
  }
  Value source =
      concat(concat(at(context, 0), zxv_to_string(argument)), at(context, 1));
  return publicPattern(source, at(context, 2), false);
}

static Value tokenizerPatterns(void) {
  Value result = zxv_object();
  for (int i = 0; i < sizeof(tokenizerRules) / sizeof(tokenizerRules[0]); i++) {
    Value source = str(tokenizerRules[i].source), flags = str(tokenizerRules[i].flags);
    const char *name = tokenizerRules[i].name;
    Value pattern =
        *tokenizerRules[i].suffix
            ? zxv_bind(parameterizedRule,
                       zxv_list(source, str(tokenizerRules[i].suffix), flags,
                                boolean(is(str(name), "listItemRegex"))))
            : publicPattern(source, flags, false);
    set(result, name, pattern);
  }
  return result;
}

static Value publicRules(void) {
  Value patterns = array(),
        result = record("block", zxv_object(), "inline", zxv_object());
  for (int i = 0; i < sizeof(expressions) / sizeof(expressions[0]); i++) {
    const char *pattern = expressions[i].pattern;
    if (!*pattern) {
      push(patterns, record("exec", zxv_bind(noMatch, missing())));
      continue;
    }
    Value rule = publicPattern(str(pattern), str(expressions[i].flags),
                               strstr(pattern, "{0,999}") != NULL);
    push(patterns, rule);
  }
  for (int i = 0; i < sizeof(rules) / sizeof(rules[0]); i++) {
    Value group = field(result, rules[i].scope);
    if (!flag(group, rules[i].dialect)) {
      set(group, rules[i].dialect, zxv_object());
    }
    set(field(group, rules[i].dialect), rules[i].name,
        at(patterns, rules[i].expression));
  }
  return result;
}

static void appendValues(Value values, Value additions) {
  if (!zxv_is_array(additions)) {
    push(values, additions);
    return;
  }
  for (int i = 0; i < length(additions); i++) {
    push(values, at(additions, i));
  }
}

static void walk(Value options, Value tokens, Value callback, Value values) {
  if (!zxv_is_array(tokens)) {
    return;
  }
  for (int i = 0; i < length(tokens); i++) {
    Value t = at(tokens, i);
    if (zxv_is_array(t)) {
      walk(options, t, callback, values);
      continue;
    }
    appendValues(values, zxv_call1(callback, t));
    Value type = field(t, "type");
    if (is(type, "list")) {
      walk(options, field(t, "items"), callback, values);
    } else if (is(type, "table")) {
      Value rows = field(t, "rows");
      for (int row = -1; row < length(rows); row++) {
        Value cells = row < 0 ? field(t, "header") : at(rows, row);
        for (int k = 0; k < length(cells); k++) {
          walk(options, field(at(cells, k), "tokens"), callback, values);
        }
      }
    } else {
      Value extensions = field(options, "extensions"), keys = missing();
      if (zxv_is_array(extensions)) {
        for (int j = 0; j < length(extensions); j++) {
          Value ext = at(extensions, j);
          if (equal(field(ext, "name"), type) && flag(ext, "childTokens")) {
            keys = field(ext, "childTokens");
          }
        }
      }
      if (truth(keys)) {
        for (int j = 0; j < length(keys); j++) {
          walk(options, zxv_get(t, at(keys, j)), callback, values);
        }
      } else {
        walk(options, field(t, "tokens"), callback, values);
      }
    }
  }
}

/* Hooks and walkTokens can answer later, with a result or any object that has a
   "then" function. */
static bool waits(Value value) {
  return truth(zxv_promise_info(value)) ||
         (is(zxv_typeof(value), "object") && !equal(value, zxv_null()) &&
          is(zxv_typeof(field(value, "then")), "function"));
}

static Value deliver(Value call, Value args) {
  return zxv_call2(at(call, 0), at(call, 1), at(args, 0));
}

/* Calls done(state, value) or failed(state, error) in a turn of its own. */
static void waitFor(Value value, Value done, Value failed, Value state) {
  if (truth(zxv_promise_info(value))) {
    zxv_awaitable_react(value, done, failed, state);
  } else if (waits(value)) {
    zxv_method2(value, "then", zxv_bind(deliver, zxv_list(done, state)),
                zxv_bind(deliver, zxv_list(failed, state)));
  } else {
    zxv_job_enqueue(done, zxv_list(state, value));
  }
}

static Value settleFailed(Value result, Value error) {
  zxv_awaitable_settle(result, error, 1);
  return missing();
}

static Value settle(Value result, Value value) {
  if (waits(value)) {
    waitFor(value, zxv_callback(settle), zxv_callback(settleFailed), result);
  } else {
    zxv_awaitable_settle(result, value, 0);
  }
  return missing();
}

/* Settles RESULT with what WORK, a call without arguments, gives. */
static Value settleWith(Value result, Value work) {
  Value outcome = zxv_protect(work);
  return truth(at(outcome, 0)) ? settle(result, at(outcome, 1))
                               : settleFailed(result, at(outcome, 1));
}

static Value call(Value context, Value args) {
  return zxv_call1(at(context, 0), at(context, 1));
}

static Value hookDone(Value state, Value value) {
  return settleWith(at(state, 0), zxv_bind(call, zxv_list(at(state, 1), value)));
}

static Value hookFailed(Value state, Value error) {
  return settleFailed(at(state, 0), error);
}

/* A walk is over when every result it collected has arrived. */
static Value walkDone(Value walk, Value value) {
  Value open = num(zxv_as_number(field(walk, "open")) - 1);
  set(walk, "open", open);
  if (equal(open, num(0))) {
    settle(field(walk, "result"), missing());
  }
  return missing();
}

static Value walkFailed(Value walk, Value error) {
  return settleFailed(field(walk, "result"), error);
}

static Value walkResults(Value values) {
  Value result = zxv_awaitable_new();
  Value walk = record("result", result, "open", num(length(values) + 1));
  for (int i = 0; i < length(values); i++) {
    waitFor(at(values, i), zxv_callback(walkDone), zxv_callback(walkFailed), walk);
  }
  walkDone(walk, missing());
  return result;
}

static Value chained(Value context, Value args) {
  Value current = at(context, 0), previous = at(context, 1), kind = at(context, 2);
  Value result = zxv_call(current, args);
  if (is(kind, "walkTokens")) {
    Value values = array();
    appendValues(values, result);
    appendValues(values, zxv_call(previous, args));
    return values;
  }
  if (is(kind, "hooks")) {
    if (truth(zxv_promise_info(result))) {
      Value next = zxv_awaitable_new();
      zxv_awaitable_react(result, zxv_callback(hookDone), zxv_callback(hookFailed),
                          zxv_list(next, previous));
      return next;
    }
    return zxv_call1(previous, result);
  }
  return equal(result, boolean(false)) ? zxv_call(previous, args) : result;
}

static void usePack(Value options, Value pack) {
  Value keys = zxv_keys(pack);
  for (int i = 0; i < length(keys); i++) {
    Value key = at(keys, i), v = zxv_get(pack, key), old = zxv_get(options, key);
    if (is(key, "async") && truth(old)) {
      continue;
    }
    if (is(key, "extensions") && zxv_is_array(v)) {
      Value list = array();
      if (truth(old)) {
        appendValues(list, old);
      }
      for (int j = 0; j < length(v); j++) {
        Value e = at(v, j);
        if (!flag(e, "name")) {
          zxv_throw(str("extension name required"));
        }
        if (flag(e, "tokenizer") && !is(field(e, "level"), "inline") &&
            !is(field(e, "level"), "block")) {
          zxv_throw(str("extension level must be 'block' or 'inline'"));
        }
        push(list, e);
      }
      v = list;
    } else if (is(key, "walkTokens") && truth(v) && truth(old)) {
      v = zxv_bind(chained, zxv_list(v, old, key));
    } else if ((is(key, "hooks") || is(key, "renderer") || is(key, "tokenizer")) &&
               truth(v)) {
      Value combined = copy(old), methods = zxv_keys(v);
      for (int j = 0; j < length(methods); j++) {
        Value name = at(methods, j), fn = zxv_get(v, name),
              before = zxv_get(combined, name);
        if (truth(before)) {
          fn = zxv_bind(chained,
                        zxv_list(fn, before,
                                 is(name, "provideLexer") || is(name, "provideParser")
                                     ? name
                                     : key));
        }
        zxv_set(combined, name, fn);
      }
      v = combined;
    }
    zxv_set(options, key, v);
  }
}

static Value stage(Value ctx, Value args) {
  Value options = field(ctx, "options"), input = at(args, 0);
  bool block = flag(ctx, "block");
  int step = (int)zxv_as_number(field(ctx, "step"));
  Value hooks = field(options, "hooks");
  set(ctx, "step", num(step + 1));
  switch (step) {
  case 0: {
    if (equal(input, missing()) || equal(input, zxv_null())) {
      zxv_throw(str("marked(): input parameter is undefined or null"));
    }
    if (!zxv_is_string(input)) {
      const char *kind = zxv_is_number(input)               ? "Number"
                         : zxv_is_array(input)              ? "Array"
                         : is(zxv_typeof(input), "boolean") ? "Boolean"
                                                            : "Object";
      zxv_throw(wrap("marked(): input parameter is of type [object ", str(kind),
                     "], string expected"));
    }
    return hook(options, "preprocess", input);
  }
  case 1:
    set(ctx, "source", input);
    return flag(hooks, "provideLexer")
               ? zxv_call1(field(hooks, "provideLexer"), boolean(block))
               : missing();
  case 2: {
    Value src = field(ctx, "source");
    if (truth(input)) {
      return zxv_call2(input, src, options);
    }
    Value lexer = createLexer(options);
    return block ? lex(lexer, src) : inlineTokens(lexer, normalize(src), array());
  }
  case 3:
    return hook(options, "processAllTokens", input);
  case 4: {
    set(ctx, "tokens", input);
    Value values = array();
    if (flag(options, "walkTokens")) {
      walk(options, input, field(options, "walkTokens"), values);
    }
    return flag(options, "async") ? walkResults(values) : values;
  }
  case 5:
    return flag(hooks, "provideParser")
               ? zxv_call1(field(hooks, "provideParser"), boolean(block))
               : missing();
  case 6:
    return truth(input) ? zxv_call2(input, field(ctx, "tokens"), options)
                        : render(options, field(ctx, "tokens"), 0);
  default:
    return hook(options, "postprocess", input);
  }
}

static Value parseSync(Value ctx, Value args) {
  Value result = field(ctx, "input");
  for (int i = 0; i < 8; i++) {
    result = stage(ctx, zxv_list(result));
  }
  return result;
}

static Value onError(Value options, Value args) {
  Value reason = at(args, 0);
  Value msg =
      flag(reason, "message") ? field(reason, "message") : zxv_to_string(reason);
  msg = concat(msg, str("\nPlease report this to https://github.com/markedjs/marked."));
  if (flag(options, "silent")) {
    return wrap("<p>An error occurred:</p><pre>", escapeHtml(msg, true), "</pre>");
  }
  zxv_throw(zxv_error(msg));
  return missing();
}

static Value reportError(Value context, Value args) {
  return onError(at(context, 0), zxv_list(at(context, 1)));
}

/* The asynchronous form runs one stage per turn. */
static Value runFailed(Value run, Value error) {
  return settleWith(field(run, "result"),
                    zxv_bind(reportError, zxv_list(field(run, "options"), error)));
}

static Value runStage(Value run, Value value) {
  double left = zxv_as_number(field(run, "left"));
  if (!left) {
    return settle(field(run, "result"), value);
  }
  set(run, "left", num(left - 1));
  Value outcome = zxv_protect(zxv_bind(call, zxv_list(field(run, "work"), value)));
  if (!truth(at(outcome, 0))) {
    return runFailed(run, at(outcome, 1));
  }
  waitFor(at(outcome, 1), zxv_callback(runStage), zxv_callback(runFailed), run);
  return missing();
}

static Value runAsync(Value work, int stages, Value input, Value options) {
  Value result = zxv_awaitable_new();
  Value run =
      record("work", work, "left", num(stages), "options", options, "result", result);
  waitFor(input, zxv_callback(runStage), zxv_callback(runFailed), run);
  return result;
}

static Value parseMarkdown(Value options, Value input, bool block) {
  Value ctx = record("options", options, "input", input, "block", boolean(block),
                     "step", num(0));
  if (flag(options, "hooks")) {
    Value hooks = copy(field(options, "hooks"));
    set(hooks, "options", options);
    set(hooks, "block", boolean(block));
    set(options, "hooks", hooks);
  }
  if (flag(options, "async")) {
    return runAsync(zxv_bind(stage, ctx), 8, input, options);
  }
  Value result = zxv_protect(zxv_bind(parseSync, ctx));
  return truth(at(result, 0)) ? at(result, 1)
                              : onError(options, zxv_list(at(result, 1)));
}

static Value invoke(Value context, Value args) {
  Value self = at(context, 0), method = at(context, 1), first = at(args, 0),
        second = at(args, 1), options = field(self, "defaults");
  if (is(method, "getDefaults")) {
    return defaults();
  }
  if (is(method, "setOptions") || is(method, "use")) {
    if (is(method, "use")) {
      for (int i = 0; i < length(args); i++) {
        usePack(options, at(args, i));
      }
    } else {
      extend(options, first);
    }
    return flag(self, "marked") ? field(self, "marked") : self;
  }
  if (is(method, "walkTokens")) {
    Value values = array();
    walk(options, first, second, values);
    return values;
  }
  if (is(method, "parse") || is(method, "parseInline")) {
    if (flag(options, "async") && equal(field(second, "async"), boolean(false))) {
      return onError(
          second,
          zxv_list(
              str("marked(): The async option was set to true by an extension. Remove "
                  "async: false from the parse options object to return a Promise.")));
    }
    options = copy(options);
    extend(options, second);
    return parseMarkdown(options, first, is(method, "parse"));
  }
  if (truth(second)) {
    options = second;
  }
  if (is(method, "lexer")) {
    return lex(createLexer(options), first);
  }
  if (is(method, "lexInline")) {
    return inlineTokens(createLexer(options), normalize(first), array());
  }
  return render(options, first, 0);
}

static Value bound(Value self, const char *method) {
  return zxv_bind(invoke, zxv_list(self, str(method)));
}

static Value instance(bool global) {
  Value self = record("defaults", defaults());
  extend(self, constructors);
  set(self, "setOptions", bound(self, "setOptions"));
  set(self, "options", field(self, "setOptions"));
  set(self, "parse", bound(self, "parse"));
  set(self, "parseInline", bound(self, "parseInline"));
  set(self, "lexer", bound(self, "lexer"));
  set(self, "parser", bound(self, "parser"));
  set(self, "use", bound(self, "use"));
  set(self, "walkTokens", bound(self, "walkTokens"));
  if (global) {
    Value fn = field(self, "parse");
    set(self, "getDefaults", bound(self, "getDefaults"));
    extend(fn, self);
    set(self, "marked", fn);
  }
  return self;
}

static Value componentMethod(Value context, Value args) {
  Value self = at(context, 0), kind = at(context, 1), name = at(context, 2),
        arg = at(args, 0), other = at(args, 1), options = field(self, "options");
  if (is(kind, "Hooks")) {
    bool block = equal(arg, missing()) ? flag(self, "block") : truth(arg);
    if (is(name, "provideLexer")) {
      return field(field(constructors, "Lexer"), block ? "lex" : "lexInline");
    }
    if (is(name, "provideParser")) {
      return field(field(constructors, "Parser"), block ? "parse" : "parseInline");
    }
    return arg;
  }
  if (is(kind, "Renderer") || is(kind, "TextRenderer")) {
    return renderBuiltin(options, name, arg, is(kind, "TextRenderer") ? 1 : 0);
  }
  if (is(kind, "Parser")) {
    if (truth(other) && equal(other, field(self, "textRenderer"))) {
      return render(options, arg, 1);
    }
    options = copy(options);
    set(options, "renderer", truth(other) ? other : field(self, "renderer"));
    return render(options, arg, 0);
  }
  if (is(kind, "Lexer")) {
    if (is(name, "lex")) {
      return lex(self, arg);
    }
    Value tokens = truth(other) ? other : array();
    if (is(name, "inline")) {
      push(field(self, "inlineQueue"), record("src", arg, "tokens", tokens));
      return tokens;
    }
    if (is(name, "blockTokens")) {
      return blockTokens(self, arg, tokens, true);
    }
    return inlineTokens(self, arg, tokens);
  }
  Value lexer = field(self, "lexer");
  if (!truth(lexer)) {
    lexer = createLexer(options);
  }
  for (int i = 0; i < 13; i++) {
    if (is(name, blockNames[i])) {
      return blockRule(lexer, i, arg, skip(arg, 0), endline(arg, 0));
    }
  }
  for (int i = 0; i < 11; i++) {
    if (is(name, inlineNames[i])) {
      Value prev = at(args, 2);
      Value links =
          i == 3 && truth(other) ? other : field(field(lexer, "tokens"), "links");
      return inlineRule(lexer, i, arg, zxv_is_string(other) ? other : arg,
                        truth(prev) ? ch(prev, 0) : 0, links);
    }
  }
  return missing();
}

static void methods(Value self, Value kind, const char *const *names, int count) {
  for (int i = 0; i < count; i++) {
    set(self, names[i], zxv_bind(componentMethod, zxv_list(self, kind, str(names[i]))));
  }
}

static Value construct(Value kind, Value args) {
  Value options = at(args, 0);
  if (!truth(options)) {
    options = defaults();
  }
  if (is(kind, "Marked")) {
    Value api = instance(false);
    for (int i = 0; i < length(args); i++) {
      if (truth(at(args, i))) {
        usePack(field(api, "defaults"), at(args, i));
      }
    }
    return api;
  }
  Value self = record("options", options);
  if (is(kind, "Lexer")) {
    static const char *const names[] = {"lex", "blockTokens", "inline", "inlineTokens"};
    self = createLexer(options);
    methods(self, kind, names, 4);
    Value tokenizer = field(options, "tokenizer");
    if (!truth(tokenizer)) {
      tokenizer = construct(str("Tokenizer"), zxv_list(options));
    }
    set(tokenizer, "lexer", self);
    set(tokenizer, "options", options);
    set(self, "tokenizer", tokenizer);
    set(options, "tokenizer", tokenizer);
    const char *dialect = flag(options, "pedantic") ? "pedantic"
                          : gfm(options)            ? "gfm"
                                                    : "normal";
    set(tokenizer, "rules",
        record("other", otherRules, "block", field(field(grammar, "block"), dialect),
               "inline",
               field(field(grammar, "inline"),
                     gfm(options) && flag(options, "breaks") ? "breaks" : dialect)));
  } else if (is(kind, "Tokenizer")) {
    methods(self, kind, blockNames, 13);
    methods(self, kind, inlineNames, 11);
  } else if (is(kind, "Parser")) {
    static const char *const names[] = {"parse", "parseInline"};
    methods(self, kind, names, 2);
    Value renderer = field(options, "renderer");
    if (!truth(renderer)) {
      renderer = construct(str("Renderer"), zxv_list(options));
    }
    set(renderer, "parser", self);
    set(renderer, "options", options);
    set(options, "renderer", renderer);
    set(self, "renderer", renderer);
    Value textRenderer = construct(str("TextRenderer"), array());
    set(textRenderer, "parser", self);
    set(self, "textRenderer", textRenderer);
  } else if (is(kind, "Hooks")) {
    static const char *const names[] = {"preprocess",       "postprocess",
                                        "processAllTokens", "emStrongMask",
                                        "provideLexer",     "provideParser"};
    methods(self, kind, names, 6);
  } else if (is(kind, "TextRenderer")) {
    static const char *const names[] = {"strong", "em",      "codespan", "del",
                                        "html",   "text",    "link",     "image",
                                        "br",     "checkbox"};
    methods(self, kind, names, 10);
  } else {
    methods(self, kind, renderNames, 22);
  }
  return self;
}

static Value zx_marked_api(void) {
  grammar = publicRules();
  otherRules = tokenizerPatterns();
  constructors = zxv_object();
  static const char *const names[] = {"Lexer",    "Parser",       "Tokenizer",
                                      "Renderer", "TextRenderer", "Hooks"};
  for (int i = 0; i < 6; i++) {
    set(constructors, names[i], zxv_bind(construct, str(names[i])));
  }
  Value api = instance(true), lexer = field(api, "Lexer"),
        parser = field(api, "Parser"), hooks = field(api, "Hooks");
  set(lexer, "lex", field(api, "lexer"));
  set(lexer, "lexInline", bound(api, "lexInline"));
  set(lexer, "rules", grammar);
  set(parser, "parse", field(api, "parser"));
  set(parser, "parseInline", bound(api, "parserInline"));
  Value pass = zxv_list(str("preprocess"), str("postprocess"), str("processAllTokens"));
  set(hooks, "passThroughHooksRespectAsync", zxv_new_set(pass));
  push(pass, str("emStrongMask"));
  set(hooks, "passThroughHooks", zxv_new_set(pass));
  set(api, "Marked", zxv_bind(construct, str("Marked")));
  return api;
}
