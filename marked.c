/* Marked 18.4.1 compatibility adapter. See MARKED-LICENSE.txt. */
#include "markdown_parser.h"

static Value defaults(void) {
  return record("async", boolean(false), "breaks", boolean(false), "extensions",
                zxv_null(), "gfm", boolean(true), "hooks", zxv_null(), "pedantic",
                boolean(false), "renderer", zxv_null(), "silent", boolean(false),
                "tokenizer", zxv_null(), "walkTokens", zxv_null());
}

#include "marked_api.h"
#include "marked_document.h"

/* Lua closures are callable but cannot be indexed like JavaScript functions. */
static Value zx_marked_member(Value function, Value key) {
  return zxv_get(function, key);
}

static void zx_module_init(void) {
  Value api = zx_marked_api();
  zxv_export("Marked", field(api, "Marked"));
  zxv_export("marked", field(api, "marked"));
  zxv_export("parse", field(api, "parse"));
  zxv_export("parseInline", field(api, "parseInline"));
  zxv_export("lexer", field(api, "lexer"));
  zxv_export("parser", field(api, "parser"));
  zxv_export("defaults", field(api, "defaults"));
  zxv_export("getDefaults", field(api, "getDefaults"));
  zxv_export("use", field(api, "use"));
  zxv_export("setOptions", field(api, "setOptions"));
  zxv_export("options", field(api, "options"));
  zxv_export("walkTokens", field(api, "walkTokens"));
  zxv_export("Lexer", field(api, "Lexer"));
  zxv_export("Parser", field(api, "Parser"));
  zxv_export("Tokenizer", field(api, "Tokenizer"));
  zxv_export("Renderer", field(api, "Renderer"));
  zxv_export("TextRenderer", field(api, "TextRenderer"));
  zxv_export("Hooks", field(api, "Hooks"));
  zxv_export("createDocument", zxv_bind(createDocument, api));
  zxv_export("member", zxv_callback(zx_marked_member));
}
