#include "case.h"
#include "value.h"
#include <stdint.h>
#include <stdlib.h>

static zx_value output_text(const uint16_t *units, size_t start, size_t end) {
  if (start == end) {
    return zxv_string("");
  }
  if (end - start == 1) {
    return zxv_char(units[start]);
  }
  size_t mid = start + (end - start) / 2;
  return zxv_concat(output_text(units, start, mid), output_text(units, mid, end));
}

static zx_value convert_case(zx_value value, zx_value mode, int upper) {
  require_string(value, "text.casing requires a string");
  int language = ZX_TEXT_CASE_DEFAULT;
  if (!zxv_equal(mode, zxv_undefined())) {
    if (!zxv_is_number(mode)) {
      zxv_throw(zxv_string("text.casing requires a numeric mode"));
    }
    double selected = zxv_as_number(mode);
    if (!(selected >= 0 && selected <= 2 && selected == (int)selected)) {
      zxv_throw(zxv_string("text.casing mode must be 0, 1 or 2"));
    }
    language = (int)selected;
  }
  value = zxv_to_string(value);
  double count = zxv_length(value);
  if (count > (SIZE_MAX / sizeof(uint16_t) - 1) / 4) {
    zxv_throw(zxv_string("text.casing size overflow"));
  }
  size_t length = (size_t)count;
  uint16_t *storage = malloc((length * 4 + 1) * sizeof *storage);
  if (!storage) {
    zxv_throw(zxv_string("text.casing out of memory"));
  }
  for (size_t i = 0; i < length; i++) {
    storage[i] = (uint16_t)zxv_char_code(value, (double)i);
  }
  uint16_t *output = storage + length;
  size_t used = zx_text_case_utf16(storage, length, output, upper, language);
  zx_value result = output_text(output, 0, used);
  free(storage);
  return result;
}

static zx_value casing(zx_value context, zx_value args) {
  return convert_case(zxv_get(args, zxv_number(0)),
                      zxv_get(args, zxv_number(1)), zxv_truth(context));
}

static void zx_module_init(void) {
  zxv_type_source(
      "export declare const lowercase: (text: string, mode?: number) => string;\n"
      "export declare const uppercase: (text: string, mode?: number) => string;\n");
  zxv_export("lowercase", zxv_bind(casing, zxv_boolean(0)));
  zxv_export("uppercase", zxv_bind(casing, zxv_boolean(1)));
}
