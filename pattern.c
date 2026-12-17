#include "pattern.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <ziran_value.h>

static zx_value checked_bytes(zx_value bytes) {
  if (!zxv_is_array(bytes)) {
    zxv_throw(zxv_string("pattern requires byte arrays"));
  }
  double length = zxv_length(bytes);
  if (!(length >= 0 && length < PTRDIFF_MAX)) {
    zxv_throw(zxv_string("pattern span too large"));
  }
  zx_value copy = zxv_array();
  for (size_t i = 0; i < (size_t)length; i++) {
    zx_value value = zxv_get(bytes, zxv_number((double)i));
    if (!zxv_is_number(value)) {
      zxv_throw(zxv_string("pattern requires integer bytes in 0..255"));
    }
    double byte = zxv_as_number(value);
    if (!(byte >= 0 && byte <= 255 && byte == floor(byte))) {
      zxv_throw(zxv_string("pattern requires integer bytes in 0..255"));
    }
    zxv_set(copy, zxv_number((double)i), value);
  }
  return copy;
}

static void copy_bytes(char *out, zx_value bytes, size_t length) {
  for (size_t i = 0; i < length; i++) {
    out[i] = (char)(unsigned char)zxv_as_number(zxv_get(bytes, zxv_number((double)i)));
  }
}

static zx_value match_at(zx_value subject, zx_value pattern, zx_value start) {
  /* Snapshot observable array reads before allocating C storage. */
  subject = checked_bytes(subject);
  pattern = checked_bytes(pattern);
  size_t length = (size_t)zxv_length(subject), count = (size_t)zxv_length(pattern);
  double offset = 0;
  if (!zxv_equal(start, zxv_undefined())) {
    if (!zxv_is_number(start)) {
      zxv_throw(zxv_string("pattern start is outside the subject"));
    }
    offset = zxv_as_number(start);
  }
  if (!(offset >= 0 && offset <= length && offset == floor(offset))) {
    zxv_throw(zxv_string("pattern start is outside the subject"));
  }
  if (count > SIZE_MAX - length - 2) {
    zxv_throw(zxv_string("pattern span too large"));
  }
  char *storage = malloc(length + count + 2);
  if (!storage) {
    zxv_throw(zxv_string("pattern out of memory"));
  }
  char *p = storage + length + 1;
  copy_bytes(storage, subject, length);
  copy_bytes(p, pattern, count);
  ZxTextPattern m = {.source_start = storage,
                     .source_end = storage + length,
                     .pattern_end = p + count};
  const char *end = zx_text_pattern_at(&m, storage + (size_t)offset, p);
  zx_value captures = zxv_array();
  if (end) {
    for (int i = 0; i < m.level; i++) {
      zx_value capture =
          zxv_record("start", zxv_number((double)(m.capture[i].start - storage)),
                     "length", zxv_number((double)m.capture[i].length));
      zxv_set(captures, zxv_number(i), capture);
    }
  }
  zx_value result = zxv_record("matched", zxv_boolean(end != NULL), "end",
                               zxv_number(end ? (double)(end - storage) : -1), "error",
                               zxv_number(m.error), "captures", captures);
  free(storage);
  return result;
}

static zx_value match_entry(zx_value context, zx_value args) {
  (void)context;
  return match_at(zxv_get(args, zxv_number(0)), zxv_get(args, zxv_number(1)),
                  zxv_get(args, zxv_number(2)));
}

static void zx_module_init(void) {
  zxv_export(
      "matchAt", zxv_bind(match_entry, zxv_undefined()),
      "(subject: number[], pattern: number[], start?: number) => { matched: boolean; "
      "end: number; error: number; captures: { start: number; length: number }[] }");
}
