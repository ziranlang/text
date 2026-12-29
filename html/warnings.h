#ifndef ZIRAN_HTML_WARNINGS_H
#define ZIRAN_HTML_WARNINGS_H
#include "document.h"

/* WHATWG HTML §16.1.1. For an attribute on a parsed element, distinguish
 * obsolete but conforming usage from other markup. A zero result does not
 * imply that the markup conforms. */
ZIRAN_HTML_API int html_obsolete_warning(const HtmlNode *element,
                                         const HtmlAttribute *attribute);
#endif
