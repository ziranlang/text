#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source(
      "export interface TextFit { size: number; height: number; naturalHeight: "
      "number; }\n"
      "export declare const chooseTextFit: (sizes: number[], heights: number[], "
      "maximum: number) => TextFit;\n");
  zxv_export("chooseTextFit", zxv_import("./text.c", "zx_text_choose_fit"));
}
