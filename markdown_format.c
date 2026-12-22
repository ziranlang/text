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
  zxv_type_source(
      "export interface MarkdownOptions { gfm?: boolean; autolinks?: boolean; "
      "tagfilter?: boolean; breaks?: boolean; pedantic?: boolean; }\n"
      "export interface MarkdownNode { kind: string; source?: string; text?: "
      "string; attributes?: Record<string, any>; children: MarkdownNode[]; }\n"
      "export interface MarkdownDocument { children: MarkdownNode[]; "
      "references: Record<string, { href: string; title?: string; }>; options: "
      "MarkdownOptions; }\n"
      "export declare const parseDocument: (source: string, options?: "
      "MarkdownOptions) => MarkdownDocument;\n"
      "export declare const parseInline: (source: string, options?: "
      "MarkdownOptions) => MarkdownNode[];\n"
      "export declare const renderHtml: (document: MarkdownDocument, options?: "
      "MarkdownOptions) => string;\n");
  zxv_export("parseDocument", zxv_bind(documentCall, missing()));
  zxv_export("parseInline", zxv_bind(inlineCall, missing()));
  zxv_export("renderHtml", zxv_bind(htmlCall, missing()));
}
