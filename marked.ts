import { zx_marked_api, zx_marked_member } from "./marked.c";

interface TokenData {
  type: string;
  raw: string;
  text?: string;
  [key: string]: any;
}

export interface Token extends TokenData {
  tokens?: TokenData[];
}

export interface MarkedOptions {
  async?: boolean;
  breaks?: boolean;
  gfm?: boolean;
  pedantic?: boolean;
  silent?: boolean;
  renderer?: any;
  tokenizer?: any;
  hooks?: any;
  extensions?: any[];
  walkTokens?: (token: Token) => any;
}

export type MarkedExtension = MarkedOptions;
export type Links = Record<string, { href: string; title?: string }>;
export type TokensList = Token[] & { links: Links };

export interface Marked {
  defaults: MarkedOptions;
  parse(src: string, options?: MarkedOptions): any;
  parseInline(src: string, options?: MarkedOptions): any;
  use(...options: MarkedExtension[]): Marked;
  setOptions(options: MarkedOptions): Marked;
  options(options: MarkedOptions): Marked;
  lexer(src: string, options?: MarkedOptions): TokensList;
  parser(tokens: Token[], options?: MarkedOptions): string;
  walkTokens(tokens: Token[], callback: (token: Token) => any): any[];
  [key: string]: any;
}
// Bind the ZX standard constructors which have no direct C intrinsics.
const api: any = zx_marked_api({
  regex: (source: string, flags: string) => new RegExp(source, flags),
  makeSet: (values: string[]) => new Set(values),
  resolve: (value: any) => Promise.resolve(value),
  all: (values: any[]) => Promise.all(values),
  error: (message: string) => new Error(message)
});
export const Marked = api.Marked as { new (...options: MarkedExtension[]): Marked };
export const marked = api.marked as {
  (src: string, options?: MarkedOptions): any;
  [key: string]: any;
};
export const parse = marked;
export const parseInline = api.parseInline as (
  src: string,
  options?: MarkedOptions
) => any;
export const lexer = api.lexer as (src: string, options?: MarkedOptions) => TokensList;
export const parser = api.parser as (
  tokens: Token[],
  options?: MarkedOptions
) => string;
export const defaults = api.defaults as MarkedOptions;
export const getDefaults = api.getDefaults as () => MarkedOptions;
export const use = api.use as (...packs: MarkedExtension[]) => typeof marked;
export const setOptions = api.setOptions as (options: MarkedOptions) => typeof marked;
export const options = setOptions;
export const walkTokens = api.walkTokens as (
  tokens: Token[],
  callback: (token: Token) => any
) => any[];
export const Lexer = api.Lexer as {
  new (options?: MarkedOptions): any;
  lex: typeof lexer;
  lexInline: (src: string, options?: MarkedOptions) => Token[];
  rules: any;
};
export const Parser = api.Parser as {
  new (options?: MarkedOptions): any;
  parse: typeof parser;
  parseInline: typeof parser;
};
export const Tokenizer = api.Tokenizer as { new (options?: MarkedOptions): any };
export const Renderer = api.Renderer as { new (options?: MarkedOptions): any };
export const TextRenderer = api.TextRenderer as { new (): any };
export const Hooks = api.Hooks as {
  new (options?: MarkedOptions): any;
  passThroughHooks: Set<string>;
  passThroughHooksRespectAsync: Set<string>;
};
export const member = zx_marked_member as (fn: unknown, name: string) => any;
