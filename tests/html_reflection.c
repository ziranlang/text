/* IDL reflection respects the element, attribute spelling and value type. */
#include "../html/internal.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>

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
  frame.name = "frame";
  assert(!strcmp(html_reflection_attribute(&frame, "src", &boolean), "src") &&
         !boolean);
  assert(!strcmp(html_reflected_property(&frame, "src").text, ""));
  assert(!html_reflection_attribute(&div, "src", &boolean));
  char *url = NULL;
  const char raw[] = "u@:/?#\\\0\xc3\xa9";
  assert(html_url_set_userinfo("https://a:b@example.org:8080/p?@#f", 0, raw,
                               sizeof(raw) - 1, &url) == 1);
  assert(!strcmp(url, "https://u%40%3A%2F%3F%23%5C%00%C3%A9:b@example.org:8080/p?@#f"));
  free(url);
  assert(html_url_set_userinfo("https://example.org/", 1, "a b", 3, &url) == 1);
  assert(!strcmp(url, "https://:a%20b@example.org/"));
  free(url);
  assert(html_url_set_userinfo("https://:x@example.org/", 1, "", 0, &url) == 1);
  assert(!strcmp(url, "https://example.org/"));
  free(url);
  assert(html_url_set_userinfo("https://u:p@example.org/", 1, "", 0, &url) == 1);
  assert(!strcmp(url, "https://u@example.org/"));
  free(url);
  assert(!html_url_set_userinfo("file://host/name", 1, "x", 1, &url) && !url);
  assert(!html_url_set_userinfo("about:blank", 0, "x", 1, &url) && !url);
  assert(!html_url_set_userinfo("blob:https://example.org/x", 0, "x", 1, &url) && !url);
  HtmlNode marquee = {.type = HTML_ELEMENT, .name = "marquee"};
  assert(html_reflected_property(&marquee, "scrollDelay").number == 85);
  assert(html_reflected_property(&marquee, "scrollAmount").number == 6);
}
