#include <ziran_value.h>

static void zx_module_init(void) {
  /* The public types of the format adapter, as the previous view declared
     them: captured beside the exports so the view stays typed. */
  zxv_type_source(
      "export declare const filled: (template: string, first: number, "
      "second?: number) => string;\n");
  zxv_export("filled", zxv_import("./text.c", "zx_text_filled"));
}
