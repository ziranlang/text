#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_type_source("export declare const trim: (text: string) => string;\n"
                  "export declare const equalIgnoringCase: (a: string, b: string) => "
                  "boolean;\n"
                  "export declare const integer: (text: string) => number;\n");
  zxv_export("trim", zxv_import("./text.c", "zx_text_trim"));
  zxv_export("equalIgnoringCase", zxv_import("./text.c", "zx_text_equal_ignoring_case"));
  zxv_export("integer", zxv_import("./text.c", "zx_text_integer"));
}
