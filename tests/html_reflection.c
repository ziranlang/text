/* IDL reflection respects the element, attribute spelling and value type. */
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
  HtmlAttribute character = {.name = "char", .value = "."};
  HtmlNode cell = {.type = HTML_ELEMENT, .name = "td", .attributes = &character};
  assert(!strcmp(html_reflected_property(&cell, "ch").text, "."));
  assert(!strcmp(html_reflection_attribute(&cell, "chOff", &boolean), "charoff") &&
         !boolean);
  assert(!strcmp(html_reflection_attribute(&cell, "noWrap", &boolean), "noWrap") &&
         boolean);
  assert(!html_reflection_attribute(&div, "ch", &boolean));
  HtmlNode anchor = {.type = HTML_ELEMENT, .name = "a"};
  assert(!strcmp(html_reflection_attribute(&anchor, "name", &boolean), "name") &&
         !boolean);
  HtmlAttribute description = {.name = "longdesc", .value = "about:blank#info"};
  HtmlNode frame = {.type = HTML_ELEMENT, .name = "iframe", .attributes = &description};
  assert(!strcmp(html_reflected_property(&frame, "longDesc").text, description.value));
  assert(!strcmp(html_reflection_attribute(&frame, "longDesc", &boolean), "longdesc") &&
         !boolean);
  assert(!html_reflection_attribute(&div, "longDesc", &boolean));
  HtmlNode marquee = {.type = HTML_ELEMENT, .name = "marquee"};
  assert(html_reflected_property(&marquee, "scrollDelay").number == 85);
  assert(html_reflected_property(&marquee, "scrollAmount").number == 6);
}
