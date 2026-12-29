#include "warnings.h"
#include "internal.h"
#include <string.h>

static int javascript_essence(const char *value) {
  static const char *const types[] = {"application/ecmascript",
                                      "application/javascript",
                                      "application/x-ecmascript",
                                      "application/x-javascript",
                                      "text/ecmascript",
                                      "text/javascript",
                                      "text/javascript1.0",
                                      "text/javascript1.1",
                                      "text/javascript1.2",
                                      "text/javascript1.3",
                                      "text/javascript1.4",
                                      "text/javascript1.5",
                                      "text/jscript",
                                      "text/livescript",
                                      "text/x-ecmascript",
                                      "text/x-javascript"};
  for (size_t i = 0; i < sizeof types / sizeof *types; i++) {
    if (html_ascii_equal(value, types[i])) {
      return 1;
    }
  }
  return 0;
}

ZIRAN_HTML_API int html_obsolete_warning(const HtmlNode *element,
                                         const HtmlAttribute *attribute) {
  if (!element || element->type != HTML_ELEMENT || element->ns != HTML_NS_HTML ||
      !attribute) {
    return 0;
  }
  const char *tag = element->name, *name = attribute->name, *value = attribute->value;
  if (!strcmp(tag, "img")) {
    return !strcmp(name, "border") && !strcmp(value, "0");
  }
  if (!strcmp(tag, "style")) {
    return !strcmp(name, "type") && html_ascii_equal(value, "text/css");
  }
  if (!strcmp(tag, "a")) {
    return !strcmp(name, "name") && *value;
  }
  if (!strcmp(tag, "input") && (!strcmp(name, "maxlength") || !strcmp(name, "size"))) {
    const char *type = html_element_attribute(element, "type");
    return type && html_ascii_equal(type, "number");
  }
  if (!strcmp(tag, "script")) {
    if (!strcmp(name, "charset")) {
      return html_ascii_equal(value, "utf-8");
    }
    if (!strcmp(name, "type")) {
      return javascript_essence(value);
    }
    if (!strcmp(name, "language")) {
      const char *type = html_element_attribute(element, "type");
      return html_ascii_equal(value, "javascript") &&
             (!type || html_ascii_equal(type, "text/javascript"));
    }
  }
  return 0;
}
