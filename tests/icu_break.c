#include <stdio.h>
#include <unicode/utypes.h>
#include <unicode/utext.h>
#include <unicode/ubrk.h>
#include <unicode/uchar.h>

static void dump(UBreakIterator *it) {
  printf("%d", ubrk_current(it));
  int32_t p;
  while ((p = ubrk_next(it)) != UBRK_DONE) {
    printf(" %d", p);
  }
  printf(" / %d %d", ubrk_next(it), ubrk_current(it));
  printf(" %d\n", ubrk_first(it));
}

int main(void) {
  UErrorCode err = U_ZERO_ERROR;
  UText ut = UTEXT_INITIALIZER;
  UBreakIterator *it = ubrk_open(UBRK_CHARACTER, "root", NULL, 0, &err);
  if (!it || U_FAILURE(err)) {
    return 1;
  }
  const char *cases[] = {"",
                         "a\r\nb",
                         "éक्ष각",
                         "👩🏽‍💻🇵🇾🇯🇵🇨1️⃣",
                         "a\0b",
                         "\xf0\x9f\x92",
                         "\xe2\x82X\x80\xcc\x81",
                         "\xc0\xaf\xed\xa0\x80\xf4\x90\x80\x80"};
  for (int i = 0; i < 8; ++i) {
    if (utext_openUTF8(&ut, cases[i], i == 4 ? 3 : -1, &err) != &ut) {
      return 2;
    }
    printf("%d ", (int)utext_nativeLength(&ut));
    ubrk_setUText(it, &ut, &err);
    if (utext_close(&ut) != &ut || U_FAILURE(err)) {
      return 3;
    }
    dump(it);
  }
  UText *heap = utext_openUTF8(NULL, "xy", -1, &err);
  if (!heap || utext_close(heap)) {
    return 4;
  }
  err = U_ILLEGAL_ARGUMENT_ERROR;
  if (utext_openUTF8(NULL, "x", -1, &err)) {
    return 5;
  }
  ubrk_setUText(it, &ut, &err);
  dump(it);
  ubrk_close(it);
  err = U_ZERO_ERROR;
  UChar units[] = {0xd83d, 0xde00, 'a', 0x301, 0xd800, 0};
  it = ubrk_open(UBRK_CHARACTER, "root", units, -1, &err);
  if (!it || U_FAILURE(err)) {
    return 6;
  }
  dump(it);
  ubrk_close(it);
  return 0;
}
