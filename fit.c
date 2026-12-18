#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("chooseTextFit", zxv_import("./text.c", "zx_text_choose_fit"));
}
