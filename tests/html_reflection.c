/* The HTML type IDL property reflects its content attribute verbatim. */
#include "../html/internal.h"
#include <assert.h>
#include <string.h>

int main(void) {
  const char *tags[] = {"style", "ul", "li", "param", "ol", "script"};
  HtmlAttribute type = {.name = "type", .value = " A/b "};
  for (size_t i = 0; i < sizeof tags / sizeof *tags; i++) {
    HtmlNode node = {.type = HTML_ELEMENT, .name = tags[i]};
    HtmlProperty value = html_reflected_property(&node, "type");
    assert(value.type == HTML_PROPERTY_STRING && !strcmp(value.text, ""));
    node.attributes = &type;
    value = html_reflected_property(&node, "type");
    assert(value.type == HTML_PROPERTY_STRING && !strcmp(value.text, type.value));
    int boolean = 1;
    const char *attribute = html_reflection_attribute(&node, "type", &boolean);
    assert(attribute && !strcmp(attribute, "type") && !boolean);
    assert(html_reflected_property(&node, "TYPE").type == HTML_PROPERTY_UNKNOWN);
  }
  HtmlNode div = {.type = HTML_ELEMENT, .name = "div", .attributes = &type};
  int boolean = 0;
  assert(!html_reflection_attribute(&div, "type", &boolean));
  assert(html_reflected_property(&div, "type").type == HTML_PROPERTY_UNKNOWN);
}
