/* Optional parsing/rendering callbacks supplied by the caller. */
static Value hook(Value options, const char *name, Value item) {
  Value fn = field(field(options, "hooks"), name);
  return truth(fn) ? zxv_call1(fn, item) : item;
}

static Value customToken(Value lexer, bool block, Value src, Value tokens) {
  Value extensions = field(field(lexer, "options"), "extensions");
  if (!zxv_is_array(extensions)) {
    return missing();
  }
  for (int i = length(extensions) - 1; i >= 0; i--) {
    Value ext = at(extensions, i), fn = field(ext, "tokenizer");
    if (truth(fn) && is(field(ext, "level"), block ? "block" : "inline")) {
      Value t = zxv_call2(fn, src, tokens);
      if (truth(t)) {
        return t;
      }
    }
  }
  return missing();
}

/* A start hint limits only the final text/paragraph rule. Earlier rules
 * (for example a code span) can still consume the entire construct. */
static Value beforeExtension(Value options, bool block, Value src) {
  Value extensions = field(options, "extensions");
  if (!zxv_is_array(extensions)) {
    return src;
  }
  int end = length(src);
  Value suffix = tail(src, 1);
  for (int i = 0; i < length(extensions); i++) {
    Value ext = at(extensions, i);
    if (flag(ext, "start") && flag(ext, "tokenizer") &&
        is(field(ext, "level"), block ? "block" : "inline")) {
      Value index = zxv_call1(field(ext, "start"), suffix);
      if (zxv_is_number(index) && zxv_as_number(index) >= 0 &&
          zxv_as_number(index) < end - 1) {
        end = 1 + (int)zxv_as_number(index);
      }
    }
  }
  return end == length(src) ? src : slice(src, 0, end);
}
