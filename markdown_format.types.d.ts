export interface MarkdownOptions {
  gfm?: boolean;
  /** Bare autolink extension; defaults to gfm. */
  autolinks?: boolean;
  /** Disallowed raw HTML extension; defaults to gfm. */
  tagfilter?: boolean;
  breaks?: boolean;
  pedantic?: boolean;
}

export interface MarkdownNode {
  kind: string;
  source?: string;
  text?: string;
  attributes?: Record<string, any>;
  children: MarkdownNode[];
}

export interface MarkdownDocument {
  children: MarkdownNode[];
  references: Record<string, { href: string; title?: string }>;
  options: MarkdownOptions;
}
