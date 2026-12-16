#include "markdown_document.h"

static Value documentCall(Value context, Value args) {
  (void)context;
  return zx_format_document(at(args, 0), at(args, 1));
}

static Value inlineCall(Value context, Value args) {
  (void)context;
  return zx_format_inline(at(args, 0), at(args, 1));
}

static Value htmlCall(Value context, Value args) {
  (void)context;
  return zx_format_html(at(args, 0), at(args, 1));
}

static void zx_module_init(void) {
  zxv_types("./markdown_format.types.d.ts");
  zxv_export("parseDocument", zxv_bind(documentCall, missing()),
             "(source: string, options?: MarkdownOptions) => MarkdownDocument");
  zxv_export("parseInline", zxv_bind(inlineCall, missing()),
             "(source: string, options?: MarkdownOptions) => MarkdownNode[]");
  zxv_export("renderHtml", zxv_bind(htmlCall, missing()),
             "(document: MarkdownDocument, options?: MarkdownOptions) => string");
}
