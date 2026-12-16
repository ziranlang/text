export interface MarkdownOptions {
  gfm?: boolean;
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
