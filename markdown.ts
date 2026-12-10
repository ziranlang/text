import { native } from "ziran/host";

type SpanStyle =
  "plain" | "strong" | "emphasis" | "code" | "link" | "strike" | "strong-emphasis";

export type MarkdownSpan = { text: string; style: SpanStyle; image?: boolean };
export type MarkdownLine = {
  // Source between LF separators, including a CR in CRLF input.
  text: string;
  kind:
    | "paragraph"
    | "heading"
    | "quote"
    | "bullet"
    | "ordered"
    | "code"
    | "rule"
    | "blank";
  level: number; // Heading depth, or zero.
  marker: string; // Block syntax omitted from the preview spans.
  spans: MarkdownSpan[];
};

export type MarkdownCursor = {
  offset: number;
  fence: string;
  width: number;
  indent: number;
};

type MarkdownStep = { line: MarkdownLine; next: MarkdownCursor | undefined };

// Read only the next physical line, carrying fenced code state across view pages.
export const markdownNext: (text: string, cursor?: MarkdownCursor) => MarkdownStep =
  native("text.markdownNext");

export const markdownLines: (text: string) => MarkdownLine[] =
  native("text.markdownLines");
