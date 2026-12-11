import { zx_text_markdown_lines, zx_text_markdown_next } from "./markdown.c";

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
const readNext = zx_text_markdown_next as (
  text: string,
  cursor: MarkdownCursor | undefined
) => MarkdownStep;
export const markdownNext = (text: string, cursor?: MarkdownCursor): MarkdownStep =>
  readNext(text, cursor);

export const markdownLines = zx_text_markdown_lines as (text: string) => MarkdownLine[];
