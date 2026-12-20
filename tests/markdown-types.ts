import { editableMarkdownLines, markdownLines, markdownNext } from "../markdown.c";
import type { MarkdownCursor, MarkdownLine, MarkdownSpan } from "../markdown.c";
import { print } from "ziran";

export function main() {
  const line: MarkdownLine = markdownLines("# Hello")[0];
  const span: MarkdownSpan = line.spans[0];
  const cursor: MarkdownCursor | undefined = markdownNext("first\nsecond").next;
  const editor: MarkdownLine = editableMarkdownLines("**bold**")[0];
  if (line.kind !== "heading" || line.level !== 1 || span.text !== "Hello") {
    throw new Error("Markdown line/inline roles");
  }
  if (cursor === undefined || cursor.offset !== 6 || editor.syntax === undefined) {
    throw new Error("Markdown cursor/editor roles");
  }
  print("Markdown roles pass");
}
