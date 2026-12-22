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
  /* The public types of the marked adapter, as the previous view
 * declared them. Captured into the descriptor table beside the
 * exports; a written declare const or function overrides what
 * inference alone captured. */
zxv_type_source(
  "interface TokenData {\n"
  "  type: string;\n"
  "  raw: string;\n"
  "  text?: string;\n"
  "  [key: string]: any;\n"
  "}\n"
  "export interface Token extends TokenData {\n"
  "  tokens?: TokenData[];\n"
  "}\n"
  "export interface MarkedOptions {\n"
  "  async?: boolean;\n"
  "  breaks?: boolean;\n"
  "  gfm?: boolean;\n"
  "  pedantic?: boolean;\n"
  "  silent?: boolean;\n"
  "  renderer?: any;\n"
  "  tokenizer?: any;\n"
  "  hooks?: any;\n"
  "  extensions?: any[];\n"
  "  walkTokens?: (token: Token) => any;\n"
  "}\n"
  "export type MarkedExtension = MarkedOptions;\n"
  "export type Links = Record<string, { href: string; title?: string }>;\n"
  "export type TokensList = Token[] & { links: Links };\n"
  "export interface Marked {\n"
  "  defaults: MarkedOptions;\n"
  "  parse(src: string, options?: MarkedOptions): any;\n"
  "  parseInline(src: string, options?: MarkedOptions): any;\n"
  "  use(...options: MarkedExtension[]): Marked;\n"
  "  setOptions(options: MarkedOptions): Marked;\n"
  "  options(options: MarkedOptions): Marked;\n"
  "  lexer(src: string, options?: MarkedOptions): TokensList;\n"
  "  parser(tokens: Token[], options?: MarkedOptions): string;\n"
  "  walkTokens(tokens: Token[], callback: (token: Token) => any): any[];\n"
  "  [key: string]: any;\n"
  "}\n"
  "export interface MarkedDocument {\n"
  "  parse(src: string, options?: MarkedOptions): any;\n"
  "  parseInline(src: string, options?: MarkedOptions): any;\n"
  "  stats(): { blocks: number; reused: number };\n"
  "}\n"
  "export interface MarkedFunction {\n"
  "  (src: string, options?: MarkedOptions): any;\n"
  "  [key: string]: any;\n"
  "}\n"
  "export declare const Marked: { new (...options: MarkedExtension[]): Marked };\n"
  "export declare const marked: MarkedFunction;\n"
  "export declare const parse: MarkedFunction;\n"
  "export declare const parseInline: (src: string, options?: MarkedOptions) => any;\n"
  "export declare const lexer: (src: string, options?: MarkedOptions) => TokensList;\n"
  "export declare const parser: (tokens: Token[], options?: MarkedOptions) => string;\n"
  "export declare const defaults: MarkedOptions;\n"
  "export declare const getDefaults: () => MarkedOptions;\n"
  "export declare const use: (...packs: MarkedExtension[]) => MarkedFunction;\n"
  "export declare const setOptions: (options: MarkedOptions) => MarkedFunction;\n"
  "export declare const options: (options: MarkedOptions) => MarkedFunction;\n"
  "export declare const walkTokens: (\n"
  "  tokens: Token[],\n"
  "  callback: (token: Token) => any\n"
  ") => any[];\n"
  "export declare const Lexer: {\n"
  "  new (options?: MarkedOptions): any;\n"
  "  lex: (src: string, options?: MarkedOptions) => TokensList;\n"
  "  lexInline: (src: string, options?: MarkedOptions) => Token[];\n"
  "  rules: any;\n"
  "};\n"
  "export declare const Parser: {\n"
  "  new (options?: MarkedOptions): any;\n"
  "  parse: (tokens: Token[], options?: MarkedOptions) => string;\n"
  "  parseInline: (tokens: Token[], options?: MarkedOptions) => string;\n"
  "};\n"
  "export declare const Tokenizer: { new (options?: MarkedOptions): any };\n"
  "export declare const Renderer: { new (options?: MarkedOptions): any };\n"
  "export declare const TextRenderer: { new (): any };\n"
  "export declare const Hooks: {\n"
  "  new (options?: MarkedOptions): any;\n"
  "  passThroughHooks: Set<string>;\n"
  "  passThroughHooksRespectAsync: Set<string>;\n"
  "};\n"
  "export declare const createDocument: () => MarkedDocument;\n"
  "export declare const member: (fn: unknown, name: string) => any;\n"
);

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
