#include "path_glob.h"
#include <ziran_value.h>

static _Noreturn void glob_fail(const char *message) {
  zxv_throw(zxv_concat(zxv_string("invalid glob: "), zxv_string(message)));
  abort();
}

/* The rules are in path_glob.h. Paths are compared as UTF-8. */
static zx_value glob_matches(zx_value pattern, zx_value path) {
  if (!zxv_is_string(pattern) || !zxv_is_string(path)) {
    glob_fail("the pattern and the path must be strings");
  }
  if (zxv_find(pattern, zxv_char(0), 0) >= 0 || zxv_find(path, zxv_char(0), 0) >= 0) {
    glob_fail("unexpected NUL");
  }
  char *glob_text = zxv_utf8(pattern), *path_text = zxv_utf8(path);
  ZiranGlob glob;
  int error = glob_text && path_text
                  ? ziran_glob_compile(glob_text, strlen(glob_text), &glob)
                  : ZIRAN_GLOB_MEMORY;
  uint32_t *room = error ? NULL : malloc(ziran_glob_room(&glob) * sizeof *room);
  int found = room && ziran_glob_match(&glob, room, path_text, strlen(path_text));
  if (!error) {
    error = room ? ZIRAN_GLOB_OK : ZIRAN_GLOB_MEMORY;
    ziran_glob_free(&glob);
  }
  free(room);
  free(glob_text);
  free(path_text);
  if (error) {
    glob_fail(ziran_glob_error(error));
  }
  return zxv_boolean(found);
}

static void zx_module_init(void) {
  zxv_type_source(
      "export declare const matches: (pattern: string, path: string) => boolean;\n");
  zxv_export("matches", zxv_callback(glob_matches));
}
