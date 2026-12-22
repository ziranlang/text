/* Portable HTML fragment parsing, shared with the native HTML renderer.
 * Parsing never executes scripts. Applications choose which nodes to display. */
#define ZIRAN_HTML_API static
#include "html/storage.c"
#include "html/references.c"
#include "html/tokenizer.c"
#include "html/document.c"
#include "html/reflection.c"
#include "encoding.h"
#include <zx.h>

static Value fragment_children(const HtmlNode *parent) {
  Value result = zx_array();
  for (const HtmlNode *node = parent->first_child; node; node = node->next_sibling) {
    Value item;
    if (node->type == HTML_TEXT) {
      item = zx_props("kind", "text", "text", zxv_string(node->data));
    } else if (node->type == HTML_ELEMENT) {
      Value attributes = zx_object();
      for (const HtmlAttribute *a = node->attributes; a; a = a->next) {
        zxv_set(attributes, zxv_string(a->name), zxv_string(a->value));
      }
      item = zx_props("kind", "element", "tag", zxv_string(node->name), "attributes",
                      attributes, "children", fragment_children(node));
    } else {
      continue;
    }
    zxv_set(result, zxv_number(zx_length(result)), item);
  }
  return result;
}

static Value fragment_call(Value context, Value args) {
  (void)context;
  Value source = zx_get(args, 0);
  if (!zxv_is_string(source)) {
    zxv_throw(zxv_string("HTML source must be a string"));
  }
  /* Lua strings carry UTF-8 bytes; parser offsets below count UTF-16 units. */
  source = zxv_to_string(source);
  double units = zx_length(source);
  if (units > (SIZE_MAX - 1) / 3) {
    zxv_throw(zxv_string("HTML source is too large"));
  }
  char *bytes = malloc((size_t)units * 3 + 1);
  if (!bytes) {
    zxv_throw(zxv_string("HTML allocation failed"));
  }
  size_t length = 0;
  for (double at = 0; at < units;) {
    unsigned scalar = zx_text_scalar(source, &at, units);
    if (scalar >= 0xd800 && scalar <= 0xdfff) {
      scalar = 0xfffd;
    }
    length += zx_text_utf8_sequence(scalar, (unsigned char *)bytes + length);
  }
  bytes[length] = 0;
  HtmlNode body = {.type = HTML_ELEMENT, .name = "body", .ns = HTML_NS_HTML};
  HtmlDocument *document = html_fragment_parse(&body, bytes, length);
  free(bytes);
  if (!document) {
    zxv_throw(zxv_string("HTML allocation failed"));
  }
  Value result = zx_props("children", fragment_children(html_document_root(document)));
  html_document_free(document);
  return result;
}

static void zx_module_init(void) {
  zxv_type_source(
      "export interface HtmlNode { kind: \"text\" | \"element\"; text?: string; "
      "tag?: string; attributes?: Record<string, string>; children?: "
      "HtmlNode[]; }\n"
      "export interface HtmlFragment { children: HtmlNode[]; }\n"
      "export declare const parseFragment: (source: string) => HtmlFragment;\n");
  zxv_export("parseFragment", zxv_bind(fragment_call, zx_undefined()));
}
