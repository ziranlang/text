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

export interface MarkedDocument {
  parse(src: string, options?: MarkedOptions): any;
  parseInline(src: string, options?: MarkedOptions): any;
  stats(): { blocks: number; reused: number };
}

export interface MarkedFunction {
  (src: string, options?: MarkedOptions): any;
  [key: string]: any;
}
