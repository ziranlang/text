#include "encoding.h"
#include "value.h"
#include "standards.h"
#include "linebreak15.h"
#include "grapheme16.h"
#include "word16.h"
#include "paragraph.h"

static uint32_t *read_points(zx_value text, size_t *n) {
  require_string(text, "Unicode input must be a string");
  double len = zxv_length(text);
  if (len > SIZE_MAX / 80) {
    zxv_throw(zxv_string("Unicode input too large"));
  }
  uint32_t *s = malloc(((size_t)len + 1) * sizeof *s);
  if (!s) {
    zxv_throw(zxv_string("Unicode allocation failed"));
  }
  *n = 0;
  for (double i = 0; i < len;) {
    unsigned c = zx_text_scalar(text, &i, len);
    s[(*n)++] = c >= 0xd800 && c <= 0xdfff ? 0xfffd : c;
  }
  return s;
}

static zx_value make_string(uint32_t *s, size_t n) {
  if (!n) {
    return zxv_string("");
  }
  if (n == 1) {
    unsigned c = s[0];
    if (c < 65536) {
      return zxv_char(c);
    }
    c -= 65536;
    return zxv_concat(zxv_char(0xd800 + (c >> 10)), zxv_char(0xdc00 + (c & 1023)));
  }
  return zxv_concat(make_string(s, n / 2), make_string(s + n / 2, n - n / 2));
}

static int select_mode(zx_value mode, int low, int high) {
  double d = checked_number(mode, "Unicode mode must be numeric");
  if (!(d >= low && d <= high && d == (int)d)) {
    zxv_throw(zxv_string("Invalid Unicode mode"));
  }
  return (int)d;
}

static zx_value transform_text(zx_value text, zx_value mode) {
  int m = select_mode(mode, 0, 6);
  size_t n;
  uint32_t *s = read_points(text, &n), *out = malloc((n * 18 + 1) * sizeof *out);
  if (!out) {
    free(s);
    zxv_throw(zxv_string("Unicode allocation failed"));
  }
  size_t used = zx_unicode_transform(s, n, m, out);
  zx_value result = make_string(out, used);
  free(s);
  free(out);
  return result;
}

static zx_value break_text(zx_value text, zx_value mode) {
  int m = select_mode(mode, 0, 7);
  if (m == 7) {
    size_t n;
    uint32_t *s = read_points(text, &n);
    zx_value result = zxv_array();
    size_t at = 0;
    push(result, zxv_number(0));
    while (at < n) {
      at += zx_w16_scan(NULL, s + at, n - at, 0);
      push(result, zxv_number(at));
    }
    free(s);
    return result;
  }
  if (m >= 4) {
    require_string(text, "Unicode input must be a string");
    zx_value result = zxv_array();
    uint8_t state = 0;
    uint16_t cluster = 0;
    double offset = 0, length = zxv_length(text);
    for (double i = 0; i < length; offset++) {
      unsigned c = zx_text_scalar(text, &i, length);
      if (c >= 0xd800 && c <= 0xdfff) c = 0xfffd;
      if (m == 4 ? zx_text_line15(&state, c) : zx_text_grapheme16(&cluster, c, m == 5)) {
        push(result, zxv_number(offset));
      }
    }
    if (offset || m != 4) {
      push(result, zxv_number(offset));
    }
    return result;
  }
  size_t n;
  uint32_t *s = read_points(text, &n);
  unsigned char *flags = malloc(n + 1);
  if (!flags || !zx_unicode_breaks(s, n, m, flags)) {
    free(s);
    free(flags);
    zxv_throw(zxv_string("Unicode allocation failed"));
  }
  zx_value result = zxv_array();
  for (size_t i = 0; i <= n; i++) {
    if (flags[i]) {
      push(result, zxv_number(i));
    }
  }
  free(flags);
  free(s);
  return result;
}

static zx_value order_text(zx_value text, zx_value mode) {
  int m = select_mode(mode, -1, 1);
  size_t n, used = 0;
  uint32_t *s = read_points(text, &n);
  BidiCharacter *items = malloc((n + 1) * sizeof *items);
  size_t *order = malloc((n + 1) * sizeof *order);
  if (!items || !order || zx_unicode_paragraph(s, n, m, items, order, &used) < 0) {
    free(items);
    free(order);
    free(s);
    zxv_throw(zxv_string("Unicode allocation failed"));
  }
  zx_value result = zxv_array();
  for (size_t i = 0; i < used; i++) {
    push(result, zxv_number(order[i]));
  }
  free(items);
  free(order);
  free(s);
  return result;
}

static void zx_module_init(void) {
  zxv_type_source(
      "export declare const transform: (text: string, mode: number) => string;\nexport "
      "declare const boundaries: (text: string, mode: number) => number[];\nexport "
      "declare const visualOrder: (text: string, direction: number) => number[];\n");
  zxv_export("transform", zxv_callback(transform_text));
  zxv_export("boundaries", zxv_callback(break_text));
  zxv_export("visualOrder", zxv_callback(order_text));
}
