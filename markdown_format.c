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
  zxv_export("parseDocument", zxv_bind(documentCall, missing()));
  zxv_export("parseInline", zxv_bind(inlineCall, missing()));
  zxv_export("renderHtml", zxv_bind(htmlCall, missing()));
}
