#include "cells.h"
#include "encoding.h"
#include "value.h"

static zx_value cell_width(zx_value codepoint, zx_value ambiguous) {
  double c = zxv_as_number(codepoint);
  if (!(c >= 0 && c <= 0x10ffff && c == (unsigned)c)) {
    return zxv_number(0);
  }
  return zxv_number(zx_text_cell_width((unsigned)c, zxv_truth(ambiguous)));
}

static zx_value display_width(zx_value text, zx_value ambiguous) {
  require_string(text, "text.displayWidth requires a string");
  text = zxv_to_string(text);
  double length = zxv_length(text), cells = 0;
  unsigned last = 0;
  for (double at = 0; at < length;) {
    unsigned c = zx_text_scalar(text, &at, length);
    if (c >= 0xd800 && c <= 0xdfff) {
      c = 0xfffd;
    }
    unsigned next = zx_text_properties(c, last, zxv_truth(ambiguous));
    if (next & ZX_TEXT_JOIN) {
      cells -= (last >> 1) & 3;
    }
    cells += (next >> 1) & 3;
    last = next;
  }
  return zxv_number(cells);
}

static void zx_module_init(void) {
  zxv_export("byteLength", zxv_import("./text.c", "zx_text_byte_length"),
             "(text: string) => number");
  zxv_export("encodeUtf8", zxv_import("./text.c", "zx_text_encode_utf8"),
             "(text: string) => number[]");
  zxv_export("decodeUtf8", zxv_import("./text.c", "zx_text_decode_utf8"),
             "(bytes: number[]) => string | undefined");
  zxv_export("cellWidth", zxv_callback(cell_width),
             "(codepoint: number, ambiguousWide?: boolean) => number");
  zxv_export("displayWidth", zxv_callback(display_width),
             "(text: string, ambiguousWide?: boolean) => number");
}
