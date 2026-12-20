// Generated from the ZX01 image descriptor table.
export type SpanStyle =
  "plain" | "strong" | "emphasis" | "code" | "link" | "strike" | "strong-emphasis";
export type MarkdownKind =
  "paragraph" | "heading" | "quote" | "bullet" | "ordered" | "code" | "rule" | "blank";

export interface MarkdownSpan {
  text: string;
  style: SpanStyle;
  image?: boolean;
}

export interface MarkdownLine {
  text: string;
  kind: MarkdownKind;
  level: number;
  marker: string;
  spans: MarkdownSpan[];
  syntax?: number[];
  contentStart?: number;
  contentEnd?: number;
}

export interface MarkdownCursor {
  offset: number;
  fence: string;
  width: number;
  indent: number;
}

export type MarkdownNextCursor = MarkdownCursor | undefined;

export interface MarkdownStep {
  line: MarkdownLine;
  next: MarkdownNextCursor;
}

export declare function markdownNext(arg0: string, arg1?: MarkdownCursor): MarkdownStep;

export declare function editableMarkdownLines(arg0: string): MarkdownLine[];

export declare function markdownLines(arg0: string): MarkdownLine[];
