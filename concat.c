#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source("export declare const concat: (parts: string[]) => string;\n");
  zxv_export("concat", zxv_import("./text.c", "zx_text_concat"));
}
