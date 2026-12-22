// Generated from the ZX01 image descriptor table.
export interface MarkedDocument {
  parse: (arg0: string, arg1?: MarkedOptions) => any;
  parseInline: (arg0: string, arg1?: MarkedOptions) => any;
  stats: () => { blocks: number; reused: number };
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
  walkTokens?: (arg0: Token) => any;
}

export interface Token {
  type: string;
  raw: string;
  text?: string;
  [key: string]: any;
  tokens?: TokenData[];
}

export interface TokenData {
  type: string;
  raw: string;
  text?: string;
  [key: string]: any;
}

export type TokensList = Token[] & { links: Links };
export type Links = Record<string, { href: string; title?: string }>;
export type MarkedFunction = ((arg0: string, arg1?: MarkedOptions) => any) & {
  [key: string]: any;
};
export type MarkedExtension = MarkedOptions;

export interface Marked {
  defaults: MarkedOptions;
  parse: (arg0: string, arg1?: MarkedOptions) => any;
  parseInline: (arg0: string, arg1?: MarkedOptions) => any;
  use: (...arg0: MarkedExtension[]) => Marked;
  setOptions: (arg0: MarkedOptions) => Marked;
  options: (arg0: MarkedOptions) => Marked;
  lexer: (arg0: string, arg1?: MarkedOptions) => TokensList;
  parser: (arg0: Token[], arg1?: MarkedOptions) => string;
  walkTokens: (arg0: Token[], arg1: (arg0: Token) => any) => any[];
  [key: string]: any;
}

export declare function member(arg0: unknown, arg1: string): any;

export declare function createDocument(): MarkedDocument;

export declare const Hooks: {
  new (arg0?: MarkedOptions): any;
  passThroughHooks: Set<string>;
  passThroughHooksRespectAsync: Set<string>;
};
export declare const TextRenderer: { new (): any };
export declare const Renderer: { new (arg0?: MarkedOptions): any };
export declare const Tokenizer: { new (arg0?: MarkedOptions): any };
export declare const Parser: {
  new (arg0?: MarkedOptions): any;
  parse: (arg0: Token[], arg1?: MarkedOptions) => string;
  parseInline: (arg0: Token[], arg1?: MarkedOptions) => string;
};
export declare const Lexer: {
  new (arg0?: MarkedOptions): any;
  lex: (arg0: string, arg1?: MarkedOptions) => TokensList;
  lexInline: (arg0: string, arg1?: MarkedOptions) => Token[];
  rules: any;
};

export declare function walkTokens(arg0: Token[], arg1: (arg0: Token) => any): any[];

export declare function options(arg0: MarkedOptions): MarkedFunction;

export declare function setOptions(arg0: MarkedOptions): MarkedFunction;

export declare function use(...arg0: MarkedExtension[]): MarkedFunction;

export declare function getDefaults(): MarkedOptions;

export declare const defaults: MarkedOptions;

export declare function parser(arg0: Token[], arg1?: MarkedOptions): string;

export declare function lexer(arg0: string, arg1?: MarkedOptions): TokensList;

export declare function parseInline(arg0: string, arg1?: MarkedOptions): any;

export declare const parse: MarkedFunction;
export declare const marked: MarkedFunction;
export declare const Marked: { new (...arg0: MarkedExtension[]): Marked };
