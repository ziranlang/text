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
