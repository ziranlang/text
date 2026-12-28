#ifndef ZIRAN_HTML_INTERNAL_H
#define ZIRAN_HTML_INTERNAL_H

#include "document.h"
#include <setjmp.h>

typedef struct HtmlBlock HtmlBlock;

typedef struct HtmlTreeNode {
  HtmlNode node;
  struct HtmlTreeNode *last_child;
  struct HtmlTreeNode *previous_sibling;
  struct HtmlTreeNode *open_parent;
  int inside_foreign;
  size_t text_capacity;
} HtmlTreeNode;

struct HtmlDocument {
  HtmlBlock *storage;
  HtmlTreeNode root;
};

typedef enum {
  HTML_TOKEN_EOF,
  HTML_TOKEN_DOCTYPE,
  HTML_TOKEN_START,
  HTML_TOKEN_END,
  HTML_TOKEN_TEXT,
  HTML_TOKEN_COMMENT,
  HTML_TOKEN_PROCESSING_INSTRUCTION
} HtmlTokenType;

typedef struct {
  HtmlTokenType type;
  const char *name;
  /* DOCTYPE identifiers are null when omitted and may be explicitly empty. */
  const char *public_id;
  const char *system_id;
  const char *data;
  size_t data_length;
  HtmlAttribute *attributes;
  int self_closing;
} HtmlToken;

typedef struct {
  HtmlDocument *document;
  jmp_buf allocation_failure;
  const char *input;
  size_t length;
  size_t cursor;
  char *buffer;
  size_t buffer_length;
  size_t buffer_capacity;
  const char *text_element;
  int text_references;
  int text_fragment;
  int scripting;
  int fragment;
  int foreign;
} HtmlParser;

ZIRAN_HTML_API HtmlDocument *html_parse_markup(const HtmlNode *context,
                                               const char *bytes, size_t length,
                                               int scripting);
ZIRAN_HTML_API void *html_allocate(HtmlParser *parser, size_t size);
ZIRAN_HTML_API unsigned short html_windows_1252(unsigned char byte);
ZIRAN_HTML_API char *html_url_normalize(const char *text);
/* Change one field of a normalized URL. Returns 1 and an owned string on
 * success, 0 for a URL without a suitable host, or -1 on allocation failure. */
ZIRAN_HTML_API int html_url_set_userinfo(const char *url, int password,
                                         const char *value, size_t length,
                                         char **result);
ZIRAN_HTML_API char *html_copy(HtmlParser *parser, const char *text, size_t length);
ZIRAN_HTML_API int html_space(unsigned char byte);
ZIRAN_HTML_API unsigned char html_ascii_lower(unsigned char byte);
ZIRAN_HTML_API int html_ascii_equal(const char *left, const char *right);
ZIRAN_HTML_API void html_append_byte(HtmlParser *parser, unsigned char byte);
ZIRAN_HTML_API void html_append_codepoint(HtmlParser *parser, unsigned long codepoint);
ZIRAN_HTML_API void html_read_reference(HtmlParser *parser, int in_attribute);
ZIRAN_HTML_API void html_preprocess(HtmlParser *parser, const char *bytes,
                                    size_t length);
ZIRAN_HTML_API void html_prepare_attributes(HtmlParser *, const char *,
                                            HtmlAttribute *);
ZIRAN_HTML_API const char *html_reflection_attribute(const HtmlNode *, const char *,
                                                     int *boolean);
ZIRAN_HTML_API HtmlToken html_next_token(HtmlParser *parser);

#endif
