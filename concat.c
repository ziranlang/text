#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("concat", zxv_import("./text.c", "zx_text_concat"),
             "(parts: string[]) => string");
}
