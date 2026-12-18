#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("markdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_lines"));
  zxv_export("editableMarkdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_editable"));
  zxv_export("markdownNext", zxv_import("./markdown_lines.c", "zx_text_markdown_next"));
}
