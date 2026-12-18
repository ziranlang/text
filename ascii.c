#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("trim", zxv_import("./text.c", "zx_text_trim"));
  zxv_export("equalIgnoringCase", zxv_import("./text.c", "zx_text_equal_ignoring_case"));
  zxv_export("integer", zxv_import("./text.c", "zx_text_integer"));
}
