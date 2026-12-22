// Generated from the ZX01 image descriptor table.
export interface MarkdownDocument {
  children: MarkdownNode[];
  references: Record<string, { href: string; title?: string }>;
  options: MarkdownOptions;
}

export interface MarkdownNode {
  kind: string;
  source?: string;
  text?: string;
  attributes?: Record<string, any>;
  children: MarkdownNode[];
}

export interface MarkdownOptions {
  gfm?: boolean;
  autolinks?: boolean;
  tagfilter?: boolean;
  breaks?: boolean;
  pedantic?: boolean;
}

export declare function renderHtml(
  arg0: MarkdownDocument,
  arg1?: MarkdownOptions
): string;

export declare function parseInline(
  arg0: string,
  arg1?: MarkdownOptions
): MarkdownNode[];

export declare function parseDocument(
  arg0: string,
  arg1?: MarkdownOptions
): MarkdownDocument;
