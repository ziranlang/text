#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_types("./fit.types.d.ts");
  zxv_export("chooseTextFit", zxv_import("./text.c", "zx_text_choose_fit"),
             "(sizes: number[], heights: number[], maximum: number) => TextFit");
}
