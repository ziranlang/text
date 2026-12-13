#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("trim", zxv_import("./text.c", "zx_text_trim"),
             "(text: string) => string");
  zxv_export("equalIgnoringCase", zxv_import("./text.c", "zx_text_equal_ignoring_case"),
             "(a: string, b: string) => boolean");
  zxv_export("integer", zxv_import("./text.c", "zx_text_integer"),
             "(text: string) => number");
}
