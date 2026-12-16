#ifndef ZIRAN_TEXT_DIAGNOSTIC_H
#define ZIRAN_TEXT_DIAGNOSTIC_H

#include <ziran_value.h>

/* Report values the way the native diagnostics named them. */
static inline const char *zx_text_type_name(zx_value value) {
  if (zxv_is_number(value)) {
    return "number";
  }
  if (zxv_is_string(value)) {
    return "string";
  }
  if (zxv_is_array(value)) {
    return "table";
  }
  if (zxv_equal(value, zxv_null()) ||
      zxv_equal(zxv_typeof(value), zxv_string("undefined"))) {
    return "nil";
  }
  zx_value type = zxv_typeof(value);
  if (zxv_equal(type, zxv_string("boolean"))) {
    return "boolean";
  }
  if (zxv_equal(type, zxv_string("function"))) {
    return "function";
  }
  return "table";
}

#endif
