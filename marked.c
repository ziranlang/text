/* Marked 18.4.1, ported to portable ZX C. See MARKED-LICENSE.txt.
 * Keep block recognition and inline expansion separate. Definitions later in
 * a document can affect links in earlier blocks, including nested containers. */
#include "value.h"
#include "encoding.h"
#include "unicode.h"
#include <stdbool.h>
#include <string.h>

typedef zx_value Value;
#define str zxv_string
#define num zxv_number
#define boolean zxv_boolean
#define truth zxv_truth
#define equal zxv_equal
#define concat zxv_concat
#define missing zxv_undefined
#define slice text_slice
#define record zxv_record
#define array zxv_array
#define is(value, name) equal(value, str(name))

static int length(Value v) {
  return (int)zxv_length(v);
}

static Value at(Value v, int i) {
  return zxv_get(v, num(i));
}

static Value field(Value v, const char *k) {
  return truth(v) ? zxv_get(v, str(k)) : missing();
}

static void set(Value v, const char *k, Value x) {
  zxv_set(v, str(k), x);
}

static bool flag(Value v, const char *k) {
  return truth(field(v, k));
}

static Value join(Value list) {
  return zxv_method1(list, "join", str(""));
}

static Value wrap(const char *before, Value text, const char *after) {
  return concat(concat(str(before), text), str(after));
}

static void extend(Value v, Value source) {
  if (!truth(source)) {
    return;
  }
  Value keys = zxv_keys(source);
  for (int i = 0; i < length(keys); i++) {
    Value key = at(keys, i);
    zxv_set(v, key, zxv_get(source, key));
  }
}

static Value copy(Value source) {
  Value result = zxv_object();
  extend(result, source);
  return result;
}

static Value tail(Value s, int from) {
  return slice(s, from, length(s));
}

static int ch(Value s, int i) {
  return i >= 0 && i < length(s) ? (int)zxv_char_code(s, i) : 0;
}

/* Delimiter flanking examines whole characters. Token offsets stay in UTF-16. */
static int scalarAt(Value s, int i) {
  int unit = ch(s, i);
  if (unit < 0xd800 || unit > 0xdfff) {
    return unit;
  }
  int high = ch(s, i - 1);
  double offset = unit >= 0xdc00 && high >= 0xd800 && high <= 0xdbff ? i - 1 : i;
  return (int)zx_text_scalar(s, &offset, length(s));
}

static bool blank(int c) {
  return c == ' ' || c == '\t';
}

static bool white(int c) {
  return c < 128 ? !c || c == ' ' || (c >= 9 && c <= 13)
                 : c == 0xfeff || (c != 0x85 && zx_text_is_space(c));
}

static bool digit(int c) {
  return c >= '0' && c <= '9';
}

static bool letter(int c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static bool word(int c) {
  return letter(c) || digit(c) || c == '_';
}

static bool punctuationAscii(int c) {
  return c >= 33 && c <= 126 && !letter(c) && !digit(c);
}

static bool punct(int c) {
  return c < 128 ? punctuationAscii(c) : zx_text_is_symbol(c);
}

static bool oneof(int c, const char *chars) {
  return c > 0 && c < 128 && strchr(chars, c) != NULL;
}

static int skip(Value s, int i) {
  while (blank(ch(s, i))) {
    i++;
  }
  return i;
}

static int repeat(Value s, int i, int c) {
  while (i < length(s) && ch(s, i) == c) {
    i++;
  }
  return i;
}

static int find(Value s, int i, const char *text) {
  return (int)zxv_as_number(zxv_method2(s, "indexOf", str(text), num(i)));
}

static int endline(Value s, int i) {
  int e = find(s, i, "\n");
  return e < 0 ? length(s) : e;
}

static bool starts(Value s, int i, const char *pattern) {
  for (int p = 0; pattern[p]; p++) {
    if (ch(s, i + p) != pattern[p]) {
      return false;
    }
  }
  return true;
}

static Value trim(Value s) {
  return zxv_method0(s, "trim");
}

static Value lower(Value s) {
  return zxv_method0(s, "toLowerCase");
}

static Value replace(Value s, const char *from, const char *to) {
  return zxv_method1(zxv_method1(s, "split", str(from)), "join", str(to));
}

static Value unescape(Value s) {
  Value parts = array();
  int a = 0;
  for (int i = 0; i < length(s); i++) {
    if (ch(s, i) == '\\' && punctuationAscii(ch(s, i + 1))) {
      push(parts, slice(s, a, i));
      a = ++i;
    }
  }
  push(parts, tail(s, a));
  return join(parts);
}

static Value normalize(Value s) {
  return find(s, 0, "\r") < 0 ? s : replace(replace(s, "\r\n", "\n"), "\r", "\n");
}

static Value label(Value text) {
  Value s = lower(zxv_method0(lower(trim(text)), "toUpperCase")), parts = array();
  int a = 0;
  for (int i = 0; i < length(s); i++) {
    if (white(ch(s, i))) {
      push(parts, slice(s, a, i));
      while (i + 1 < length(s) && white(ch(s, i + 1))) {
        i++;
      }
      a = i + 1;
    }
  }
  push(parts, tail(s, a));
  return zxv_method1(parts, "join", str(" "));
}

static int referenceEnd(Value s, int atIndex, int *code) {
  int i = atIndex + 1;
  *code = -1;
  if (ch(s, i) == '#') {
    i++;
    int base = 10;
    if (oneof(ch(s, i), "xX")) {
      base = 16;
      i++;
    }
    int start = i, n = 0;
    while (i - start < (base == 10 ? 7 : 6)) {
      int c = ch(s, i);
      if (!digit(c) && !(base == 16 && oneof(c, "abcdefABCDEF"))) {
        break;
      }
      n = n * base + (digit(c) ? c - '0' : (c | 32) - 'a' + 10);
      i++;
    }
    if (i == start || ch(s, i) != ';') {
      return 0;
    }
    *code = n == 0 || n > 0x10ffff || (n >= 0xd800 && n <= 0xdfff) ? 0xfffd : n;
  } else {
    while (word(ch(s, i))) {
      i++;
    }
    if (i == atIndex + 1 || ch(s, i) != ';') {
      return 0;
    }
  }
  return i + 1;
}

static Value numericReferences(Value s) {
  if (find(s, 0, "&#") < 0) {
    return s;
  }
  Value parts = array();
  int a = 0;
  bool decoded = false;
  for (int i = 0; i < length(s); i++) {
    if (ch(s, i) == '&') {
      int code, end = referenceEnd(s, i, &code);
      if (end && code < 0) {
        continue;
      }
      push(parts, slice(s, a, i));
      if (code >= 0) {
        decoded = true;
      }
      if (code < 0 || code == 38) {
        push(parts, str("&amp;"));
      } else if (code <= 65535) {
        push(parts, zxv_char(code));
      } else {
        code -= 65536;
        push(parts, zxv_char(0xd800 + code / 1024));
        push(parts, zxv_char(0xdc00 + code % 1024));
      }
      if (end) {
        i = end - 1;
      }
      a = i + 1;
    }
  }
  if (!decoded) {
    return s;
  }
  push(parts, tail(s, a));
  return join(parts);
}

static Value escapeHtml(Value s, bool literal) {
  Value parts = array();
  int start = 0;
  for (int i = 0; i < length(s); i++) {
    int c = ch(s, i), code;
    if (!oneof(c, "&<>\"'") || (c == '&' && !literal && referenceEnd(s, i, &code))) {
      continue;
    }
    push(parts, slice(s, start, i));
    push(parts, str(c == '&'    ? "&amp;"
                    : c == '<'  ? "&lt;"
                    : c == '>'  ? "&gt;"
                    : c == '\"' ? "&quot;"
                                : "&#39;"));
    start = i + 1;
  }
  if (!start) {
    return s;
  }
  push(parts, tail(s, start));
  return join(parts);
}

static void encodedByte(Value parts, int c) {
  const char *hex = "0123456789ABCDEF";
  push(parts, str("%"));
  push(parts, zxv_char(hex[c / 16]));
  push(parts, zxv_char(hex[c % 16]));
}

static Value cleanUrl(Value s) {
  Value parts = array();
  int start = 0;
  for (int i = 0; i < length(s); i++) {
    int c = ch(s, i);
    if (word(c) || oneof(c, ";/?:@&=+$,#-!.~*'()%")) {
      continue;
    }
    push(parts, slice(s, start, i));
    double offset = i;
    unsigned scalar = zx_text_scalar(s, &offset, length(s));
    if (scalar >= 0xd800 && scalar <= 0xdfff) {
      return zxv_null();
    }
    i = (int)offset - 1;
    unsigned char bytes[4];
    size_t count = zx_text_utf8_sequence(scalar, bytes);
    for (size_t j = 0; j < count; j++) {
      encodedByte(parts, bytes[j]);
    }
    start = i + 1;
  }
  push(parts, tail(s, start));
  return join(parts);
}

static Value defaults(void) {
  return record("async", boolean(false), "breaks", boolean(false), "extensions",
                zxv_null(), "gfm", boolean(true), "hooks", zxv_null(), "pedantic",
                boolean(false), "renderer", zxv_null(), "silent", boolean(false),
                "tokenizer", zxv_null(), "walkTokens", zxv_null());
}

static bool gfm(Value options) {
  return flag(options, "gfm") && !flag(options, "pedantic");
}

static Value token(const char *type, Value raw) {
  return record("type", str(type), "raw", raw);
}

static Value textToken(const char *type, Value raw, Value text) {
  Value t = token(type, raw);
  set(t, "text", text);
  return t;
}

static Value queued(Value lexer, Value t) {
  Value children = array();
  set(t, "tokens", children);
  push(field(lexer, "inlineQueue"),
       record("src", field(t, "text"), "tokens", children));
  return t;
}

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

static void advance(Value t) {
  if (!flag(t, "raw")) {
    zxv_throw(str("Tokenizer returned an empty token"));
  }
}

#include "marked_inline.h"
#include "marked_blocks.h"
#include "marked_render.h"
#include "marked_api.h"
#include "marked_document.h"

/* Lua closures are callable but cannot be indexed like JavaScript functions. */
static Value zx_marked_member(Value function, Value key) {
  return zxv_get(function, key);
}

static void zx_module_init(void) {
  zxv_types("./marked.types.d.ts");
  Value api = zx_marked_api();
  zxv_export("Marked", field(api, "Marked"),
             "{ new (...options: MarkedExtension[]): Marked }");
  zxv_export("marked", field(api, "marked"), "MarkedFunction");
  zxv_export("parse", field(api, "parse"), "MarkedFunction");
  zxv_export("parseInline", field(api, "parseInline"),
             "(src: string, options?: MarkedOptions) => any");
  zxv_export("lexer", field(api, "lexer"),
             "(src: string, options?: MarkedOptions) => TokensList");
  zxv_export("parser", field(api, "parser"),
             "(tokens: Token[], options?: MarkedOptions) => string");
  zxv_export("defaults", field(api, "defaults"), "MarkedOptions");
  zxv_export("getDefaults", field(api, "getDefaults"), "() => MarkedOptions");
  zxv_export("use", field(api, "use"),
             "(...packs: MarkedExtension[]) => MarkedFunction");
  zxv_export("setOptions", field(api, "setOptions"),
             "(options: MarkedOptions) => MarkedFunction");
  zxv_export("options", field(api, "options"),
             "(options: MarkedOptions) => MarkedFunction");
  zxv_export("walkTokens", field(api, "walkTokens"),
             "(tokens: Token[], callback: (token: Token) => any) => any[]");
  zxv_export("Lexer", field(api, "Lexer"),
             "{ new (options?: MarkedOptions): any; lex: (src: string, options?: "
             "MarkedOptions) => TokensList; lexInline: (src: string, options?: "
             "MarkedOptions) => Token[]; rules: any }");
  zxv_export("Parser", field(api, "Parser"),
             "{ new (options?: MarkedOptions): any; parse: (tokens: Token[], options?: "
             "MarkedOptions) => string; parseInline: (tokens: Token[], options?: "
             "MarkedOptions) => string }");
  zxv_export("Tokenizer", field(api, "Tokenizer"),
             "{ new (options?: MarkedOptions): any }");
  zxv_export("Renderer", field(api, "Renderer"),
             "{ new (options?: MarkedOptions): any }");
  zxv_export("TextRenderer", field(api, "TextRenderer"), "{ new (): any }");
  zxv_export("Hooks", field(api, "Hooks"),
             "{ new (options?: MarkedOptions): any; passThroughHooks: Set<string>; "
             "passThroughHooksRespectAsync: Set<string> }");
  zxv_export("createDocument", zxv_bind(createDocument, api), "() => MarkedDocument");
  zxv_export("member", zxv_callback(zx_marked_member),
             "(fn: unknown, name: string) => any");
}
