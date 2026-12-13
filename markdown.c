#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_types("./markdown.types.d.ts");
  zxv_export("markdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_lines"),
             "(text: string) => MarkdownLine[]");
  zxv_export("editableMarkdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_editable"),
             "(text: string) => MarkdownLine[]");
  zxv_export("markdownNext", zxv_import("./markdown_lines.c", "zx_text_markdown_next"),
             "(text: string, cursor?: MarkdownCursor) => MarkdownStep");
}
