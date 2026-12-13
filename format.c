#include <ziran_value.h>

static void zx_module_init(void) {
  zxv_export("filled", zxv_import("./text.c", "zx_text_filled"),
             "(template: string, first: number, second?: number) => string");
}
