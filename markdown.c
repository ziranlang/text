#include <ziran_value.h>

typedef enum SpanStyle {
  SpanStyle_plain,
  SpanStyle_strong,
  SpanStyle_emphasis,
  SpanStyle_code,
  SpanStyle_link,
  SpanStyle_strike,
  ZX_NAME("strong-emphasis") SpanStyle_strong_emphasis
} SpanStyle;

typedef enum MarkdownKind {
  MarkdownKind_paragraph,
  MarkdownKind_heading,
  MarkdownKind_quote,
  MarkdownKind_bullet,
  MarkdownKind_ordered,
  MarkdownKind_code,
  MarkdownKind_rule,
  MarkdownKind_blank
} MarkdownKind;

typedef struct MarkdownSpan {
  const char *text;
  SpanStyle style;
  ZX_OPTIONAL _Bool image;
} MarkdownSpan;

typedef struct MarkdownLine {
  const char *text;
  MarkdownKind kind;
  double level;
  const char *marker;
  ZX_ARRAY MarkdownSpan spans;
  ZX_OPTIONAL ZX_ARRAY double syntax;
  ZX_OPTIONAL double contentStart;
  ZX_OPTIONAL double contentEnd;
} MarkdownLine;

typedef struct MarkdownCursor {
  double offset;
  const char *fence;
  double width;
  double indent;
} MarkdownCursor;

typedef union MarkdownNextCursor {
  MarkdownCursor cursor;
  ZX_UNDEFINED zx_value absent;
} MarkdownNextCursor;

typedef struct MarkdownStep {
  MarkdownLine line;
  MarkdownNextCursor next;
} MarkdownStep;

extern ZX_ARRAY MarkdownLine markdownLines(const char *text);
extern ZX_ARRAY MarkdownLine editableMarkdownLines(const char *text);
extern MarkdownStep
markdownNext(const char *text,
             /* Omitted state starts at the beginning of the document. */
             ZX_OPTIONAL MarkdownCursor cursor);

static void zx_module_init(void) {
  zxv_declared_public();
  zxv_export("markdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_lines"));
  zxv_export("editableMarkdownLines",
             zxv_import("./markdown_lines.c", "zx_text_markdown_editable"));
  zxv_export("markdownNext", zxv_import("./markdown_lines.c", "zx_text_markdown_next"));
}
