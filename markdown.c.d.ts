import type { MarkdownCursor, MarkdownLine } from "./markdown";

export declare function zx_text_markdown_lines(text: string): MarkdownLine[];

export declare function zx_text_markdown_next(
  text: string,
  cursor: MarkdownCursor | undefined
): { line: MarkdownLine; next: MarkdownCursor | undefined };

export declare function zx_text_markdown_editable(text: string): MarkdownLine[];
