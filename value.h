#ifndef ZIRAN_TEXT_VALUE_H
#define ZIRAN_TEXT_VALUE_H

#include <math.h>
#include <stddef.h>
#include <ziran_value.h>

static void require_string(zx_value text, const char *message) {
  if (!zxv_is_string(text)) {
    zxv_throw(zxv_string(message));
  }
}

static void require_array(zx_value array, const char *message) {
  if (!zxv_is_array(array)) {
    zxv_throw(zxv_string(message));
  }
}

static void number_error(zx_value value, zx_value prefix) {
  zx_value type = zxv_typeof(value);
  if (zxv_equal(value, zxv_undefined()) || zxv_equal(value, zxv_null())) {
    type = zxv_string("nil");
  } else if (zxv_equal(type, zxv_string("object"))) {
    type = zxv_string("table");
  }
  zxv_throw(zxv_concat(zxv_concat(prefix, type), zxv_char(')')));
}

static double checked_number(zx_value value, const char *prefix) {
  if (!zxv_is_number(value)) {
    number_error(value, zxv_string(prefix));
  }
  return zxv_as_number(value);
}

static zx_value text_slice(zx_value text, double start, double end) {
  return zxv_method2(text, "slice", zxv_number(start), zxv_number(end));
}

static void push(zx_value array, zx_value item) {
  zxv_set(array, zxv_number(zxv_length(array)), item);
}

/* Balance concatenations to bound copying on runners with flat strings. */
static zx_value join_parts(zx_value parts, double start, double end) {
  double length = end - start;
  if (length <= 32) {
    zx_value result = zxv_string("");
    for (double at = start; at < end; at++) {
      result = zxv_concat(result, zxv_get(parts, zxv_number(at)));
    }
    return result;
  }
  double middle = start + floor(length / 2);
  zx_value left = join_parts(parts, start, middle);
  zx_value right = join_parts(parts, middle, end);
  return zxv_concat(left, right);
}

#endif
