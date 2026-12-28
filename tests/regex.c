#include "../regex.h"
#include <assert.h>
#include <stdio.h>

static ZxRegex *compile_pattern(const char *pattern, int flags) {
  ZxRegexError error;
  ZxRegex *re = zx_regex_compile(pattern, strlen(pattern), flags, &error);
  assert(re && error == ZX_REGEX_OK);
  return re;
}

int main(void) {
  ZxRegexMatch result;
  ZxRegex *re = compile_pattern("(a|aa)(a?)", 0);
  const int longest = ZX_REGEX_LONGEST | ZX_REGEX_REPEAT_CAPTURES;
  assert(zx_regex_search(re, "aa", 2, 0, 0, 0, &result));
  assert(result.end[1] == 1 && result.start[2] == 1);
  assert(zx_regex_search_options(re, "aa", 2, 0, 0, 0, longest, &result));
  assert(result.end[1] == 2 && result.start[2] == 2);
  assert(zx_regex_search(re, "aa", 2, 0, 0, 0, &result));
  assert(result.end[1] == 1 && result.start[2] == 1);
  zx_regex_free(re);

  re = compile_pattern("((ab)|(a))*", 0);
  assert(zx_regex_search_options(re, "aab", 3, 0, 0, 0, longest, &result));
  assert(result.end[0] == 3 && result.start[1] == 1 && result.start[2] == 1);
  assert(result.start[3] == -1 && result.end[3] == -1);
  assert(zx_regex_search(re, "aab", 3, 0, 0, 0, &result));
  assert(result.start[3] == 0 && result.end[3] == 1);
  zx_regex_free(re);

  re = compile_pattern("([ab]|aa)*", 0);
  assert(zx_regex_search_options(re, "aa!", 3, 0, 0, 0, longest, &result));
  assert(result.start[1] == 0 && result.end[1] == 2);
  zx_regex_free(re);
  re = compile_pattern("(a?)*", 0);
  assert(zx_regex_search_options(re, "aa", 2, 0, 0, 0, longest, &result));
  assert(result.start[1] == 2 && result.end[1] == 2);
  zx_regex_free(re);

  re = compile_pattern("^a$", 0);
  assert(zx_regex_search(re, "a\n", 2, 0, 0, 0, &result));
  assert(!zx_regex_search_options(re, "a\n", 2, 0, 0, 0, ZX_REGEX_STRICT_END, &result));
  assert(!zx_regex_search_options(re, "a", 1, 0, 0, 0, ZX_REGEX_NOTBOL, &result));
  assert(!zx_regex_search_options(re, "a", 1, 0, 0, 0, ZX_REGEX_NOTEOL, &result));
  assert(result.error == ZX_REGEX_OK);
  zx_regex_free(re);

  re = compile_pattern("^a$", ZX_REGEX_MULTILINE);
  assert(zx_regex_search_options(re, "b\na\nx", 5, 0, 0, 0,
                                 ZX_REGEX_NOTBOL | ZX_REGEX_NOTEOL, &result));
  assert(result.start[0] == 2 && result.end[0] == 3);
  zx_regex_free(re);
  re = compile_pattern("\\<a\\>", ZX_REGEX_WORD_EDGES);
  assert(zx_regex_search(re, "aa_ a ", 6, 0, 0, 0, &result));
  assert(result.start[0] == 4 && result.end[0] == 5);
  zx_regex_free(re);
  re = compile_pattern("\\<a\\>", 0);
  assert(zx_regex_search(re, "<a>", 3, 0, 0, 1, &result));
  zx_regex_free(re);
  re = compile_pattern("(a|aa)*", 0);
  assert(!zx_regex_search_options(re, "aaaaaaaaaaaaaaaaaaaaaa", 22, 0, 0, 0, longest,
                                  &result));
  assert(result.error == ZX_REGEX_STEP_LIMIT);
  assert(zx_regex_search(re, "aaa", 3, 0, 0, 0, &result));
  zx_regex_free(re);
  ZxRegexError error;
  assert(!zx_regex_compile("(?=abc)", 7, 0, &error) && error == ZX_REGEX_BAD_EXTENSION);
  re = compile_pattern("(?=(a+))a*b\\1", ZX_REGEX_LOOKAROUND);
  assert(zx_regex_search(re, "baabac", 6, 0, 0, 0, &result));
  assert(result.start[0] == 2 && result.end[0] == 5 && result.end[1] == 3);
  zx_regex_free(re);
  re = compile_pattern("(?=(a))b|a", ZX_REGEX_LOOKAROUND);
  assert(zx_regex_search(re, "a", 1, 0, 1, 1, &result));
  assert(result.start[1] == -1 && result.end[1] == -1 && !result.last);
  zx_regex_free(re);
  re = compile_pattern("(?<=(ab|cd))e(?!f)", ZX_REGEX_LOOKAROUND);
  assert(zx_regex_search(re, "abefcde", 7, 0, 0, 0, &result));
  assert(result.start[0] == 6 && result.start[1] == 4 && result.end[1] == 6);
  zx_regex_free(re);
  re = compile_pattern("(?<!x)y(?=z(?!a))", ZX_REGEX_LOOKAROUND);
  assert(zx_regex_search(re, "xyz yz", 6, 0, 0, 0, &result));
  assert(result.start[0] == 4 && result.end[0] == 5);
  assert(zx_regex_search(re, "yz", 2, 0, 1, 0, &result));
  assert(!zx_regex_search(re, "yza", 3, 0, 1, 0, &result));
  zx_regex_free(re);
  re = compile_pattern("(?<=a{2})b", ZX_REGEX_LOOKAROUND);
  assert(zx_regex_search(re, "aab", 3, 2, 1, 1, &result));
  zx_regex_free(re);

  assert(!zx_regex_compile("(?<=a*)b", 8, ZX_REGEX_LOOKAROUND, &error));
  assert(error == ZX_REGEX_VARIABLE_LOOKBEHIND);
  assert(!zx_regex_compile("(?<!a|bc)d", 10, ZX_REGEX_LOOKAROUND, &error));
  assert(error == ZX_REGEX_VARIABLE_LOOKBEHIND);
  int utf = ZX_REGEX_LOOKAROUND | ZX_REGEX_UTF8 | ZX_REGEX_UNICODE_CLASSES;
  re = compile_pattern("(?<=\\w{2}-)[α-ω]+", utf);
  assert(zx_regex_search(re, "αβ-γδ", strlen("αβ-γδ"), 0, 0, 1, &result));
  assert(result.start[0] == 5 && result.end[0] == 9);
  zx_regex_free(re);
  re = compile_pattern("^.(?=\\d)\\w$", utf);
  assert(zx_regex_search(re, "🐾٣", strlen("🐾٣"), 0, 1, 1, &result));
  zx_regex_free(re);
  re = compile_pattern("^\\s\\S$", utf | ZX_REGEX_SEPARATOR_SPACE);
  assert(zx_regex_search(re, "\034!", 2, 0, 1, 1, &result));
  zx_regex_free(re);
  re = compile_pattern("^\\S$", utf);
  assert(zx_regex_search(re, "\034", 1, 0, 1, 1, &result));
  zx_regex_free(re);
  assert(!zx_regex_compile("\xff", 1, utf, &error) && error == ZX_REGEX_BAD_UTF8);
  re = compile_pattern("^..$", 0);
  assert(zx_regex_search(re, "π", strlen("π"), 0, 1, 1, &result));
  zx_regex_free(re);
  puts("regex search options passed");
  return 0;
}
