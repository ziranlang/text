/* Shared block and inline grammar. Configuration is explicit; no public API
 * defaults, constructors, cache, hooks lifecycle or Marked exports live here. */
#include "markdown_values.h"
#include "markdown_policy.h"

static Value createLexer(Value options) {
  Value tokens = array();
  set(tokens, "links", zxv_object());
  return record("tokens", tokens, "inlineQueue", array(), "state",
                record("inLink", boolean(false), "inRawBlock", boolean(false),
                       "linkEmitted", boolean(false), "linkParenPossible",
                       boolean(true), "inBlockquote", boolean(false), "top",
                       boolean(true)),
                "options", options);
}

#include "markdown_inline.h"
#include "markdown_blocks.h"
#include "markdown_render.h"
