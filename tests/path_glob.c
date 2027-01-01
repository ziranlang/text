/* cc -std=c99 -Wall -Wextra -Werror -fsanitize=address,undefined -I.. path_glob.c &&
 * ./a.out */
#include <assert.h>
#include <stdio.h>
#include <path_glob.h>

static int match(const char *pattern, const char *path) {
  ZiranGlob glob;
  int error = ziran_glob_compile(pattern, strlen(pattern), &glob);
  if (error) {
    assert(!glob.steps && !glob.tail && !glob.classes);
    return -error;
  }
  uint32_t *room = malloc(ziran_glob_room(&glob) * sizeof *room);
  char *exact = malloc(strlen(path) + 1); /* Without a terminator for the sanitizers. */
  assert(room && exact);
  memcpy(exact, path, strlen(path));
  exact = realloc(exact, strlen(path) ? strlen(path) : 1);
  int found = ziran_glob_match(&glob, room, exact, strlen(path));
  assert(found == ziran_glob_match(&glob, room, exact, strlen(path)));
  free(exact);
  free(room);
  ziran_glob_free(&glob);
  return found;
}

int main(void) {
  static const struct {
    const char *pattern, *path;
    int result;
  } cases[] = {
      {"", "", 1},
      {"", "a", 0},
      {"*.env", ".env", 1},
      {"*.env", "a/.env", 0},
      {"**/*.env", ".env", 1},
      {"**/*.env", "a/b/c.env", 1},
      {"**/*.env", "a/b/c.envy", 0},
      {"**", "a/b", 1},
      {"a/**", "a/b/c", 1},
      {"a/**", "a", 0},
      {"a/**/b", "a/b", 1},
      {"a/**/b", "a/x/y/b", 1},
      {"a/**/b", "ab", 0},
      {"a**b", "a/b", 0},
      {"a**b", "axxb", 1},
      {"?", "/", 0},
      {"?", "\xc3\xa9", 0},
      {"??", "\xc3\xa9", 1},
      {"[a-c]x", "bx", 1},
      {"[!a-c]x", "bx", 0},
      {"[^a-c]x", "dx", 1},
      {"[!a]", "/", 1},
      {"[]-]", "]", 1},
      {"[]-]", "-", 1},
      {"[a-]", "-", 1},
      {"[a-b-d]", "c", 1},
      {"[*.env", "[literal.env", 1},
      {"\\[*", "[x", 1},
      {"[\xc3\xa9]", "\xa9", 1},
      {"{a,b/{c,d}}.x", "b/d.x", 1},
      {"{a,b/{c,d}}.x", "b/.x", 0},
      {"{,a}", "", 0},
      {"{,a}", "a", 1},
      {"{,}x", "x", 1},
      {"{**/a,b}", "x/y/a", 1},
      {"x{/**,y}", "x/a/b", 1},
      {"a,b", "a,b", 1},
      {"a\\*", "a*", 1},
      {"a\\*", "ab", 0},
      {"a\\", "a", -ZIRAN_GLOB_ESCAPE},
      {"[z-a]", "a", -ZIRAN_GLOB_RANGE},
      {"[z-a", "a", -ZIRAN_GLOB_RANGE},
      {"{a", "a", -ZIRAN_GLOB_UNCLOSED},
      {"a}", "a", -ZIRAN_GLOB_UNOPENED},
  };

  int failed = 0;
  for (size_t i = 0; i < sizeof cases / sizeof *cases; i++) {
    int result = match(cases[i].pattern, cases[i].path);
    if (result != cases[i].result) {
      printf("%s on %s: %d\n", cases[i].pattern, cases[i].path, result);
      failed = 1;
    }
  }
  char deep[2 * ZIRAN_GLOB_DEPTH + 4] = {0};
  memset(deep, '{', ZIRAN_GLOB_DEPTH + 1);
  failed |= match(deep, "") != -ZIRAN_GLOB_NESTED;
  deep[ZIRAN_GLOB_DEPTH] = 'a';
  memset(deep + ZIRAN_GLOB_DEPTH + 1, '}', ZIRAN_GLOB_DEPTH);
  failed |= match(deep, "a") != 1;
  /* Takes exponential time when a matcher tries one choice after the other. */
  char many[512] = {0}, path[4096];
  for (size_t i = 0; i < 100; i++) {
    memcpy(many + i * 5, "{a,*}", 5);
  }
  memset(path, 'a', sizeof path - 1);
  path[sizeof path - 1] = 0;
  failed |= match(many, path) != 1;
  path[sizeof path - 2] = '/';
  failed |= match(many, path) != 0;
  assert(!strcmp(ziran_glob_error(ZIRAN_GLOB_ESCAPE), "dangling '\\'"));
  printf("%s\n", failed ? "FAIL" : "ok");
  return failed;
}
