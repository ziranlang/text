/* UTF-8, UTF-16 and wchar_t text on plain buffers. Builds as a program of Ziran
 * and as an ordinary native one. */
#include "../ziran_text.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* aä€😀Z, U+FFFF and U+10FFFF: every width and the last number of three. */
static const char utf8[] =
    "a\xc3\xa4\xe2\x82\xac\xf0\x9f\x98\x80Z\xef\xbf\xbf\xf4\x8f\xbf\xbf";
static const uint16_t utf16[] = {0x61, 0xe4,   0x20ac, 0xd83d, 0xde00,
                                 0x5a, 0xffff, 0xdbff, 0xdfff};
static const unsigned points[] = {0x61, 0xe4, 0x20ac, 0x1f600, 0x5a, 0xffff, 0x10ffff};

enum { BYTES = sizeof utf8 - 1, UNITS = 9, POINTS = 7 };

static void is(ZxTextResult result, ZxTextStatus status, size_t read, size_t written) {
  assert(result.status == status);
  assert(result.read == read);
  assert(result.written == written);
}

/* Convert in pieces of PIECE input bytes into ROOM units at a time. */
static void pieces(size_t piece, size_t room) {
  uint16_t out[UNITS + 1];
  char kept[4 + BYTES], back[BYTES + 1];
  size_t held = 0, at = 0, total = 0;
  while (at < BYTES || held) {
    size_t take = BYTES - at < piece ? BYTES - at : piece;
    memcpy(kept + held, utf8 + at, take);
    held += take;
    at += take;
    size_t start = 0;
    ZxTextResult result;
    do {
      size_t left = UNITS - total;
      result = zx_text_utf8_to_utf16(kept + start, held - start, out + total,
                                     left < room ? left : room);
      start += result.read;
      total += result.written;
      assert(result.status != ZX_TEXT_INVALID);
    } while (result.status == ZX_TEXT_FULL);
    assert(result.status == ZX_TEXT_OK || at < BYTES);
    memmove(kept, kept + start, held - start);
    held -= start;
    assert(held < 4);
  }
  assert(total == UNITS && !memcmp(out, utf16, sizeof utf16));
  size_t from = 0, length = 0;
  while (from < UNITS) {
    size_t end = from + piece < UNITS ? from + piece : UNITS;
    ZxTextResult result;
    do {
      size_t left = BYTES - length;
      result = zx_text_utf16_to_utf8(out + from, end - from, back + length,
                                     left < room + 2 ? left : room + 2);
      from += result.read;
      length += result.written;
      if (result.status == ZX_TEXT_SPLIT) {
        assert(end < UNITS);
        end++;
      }
      assert(result.status != ZX_TEXT_INVALID);
    } while (result.status != ZX_TEXT_OK);
  }
  assert(length == BYTES && !memcmp(back, utf8, BYTES));
}

static void invalid(const char *text, size_t length, ZxTextStatus status, size_t read) {
  uint16_t units[8];
  wchar_t wide[8];
  assert(!zx_text_utf8_valid((const unsigned char *)text, length));
  is(zx_text_utf8_to_utf16(text, length, units, 8), status, read, read);
  is(zx_text_utf8_to_wide(text, length, wide, 8), status, read, read);
  is(zx_text_utf8_to_utf16(text, length, NULL, 0), status, read, read);
}

int main(void) {
  for (size_t piece = 1; piece <= BYTES; piece++) {
    for (size_t room = 2; room <= UNITS; room++) {
      pieces(piece, room);
    }
  }
  is(zx_text_utf8_to_utf16(utf8, BYTES, NULL, 0), ZX_TEXT_OK, BYTES, UNITS);
  is(zx_text_utf16_to_utf8(utf16, UNITS, NULL, 0), ZX_TEXT_OK, UNITS, BYTES);
  is(zx_text_utf8_to_utf16(utf8, 0, NULL, 0), ZX_TEXT_OK, 0, 0);
  assert(zx_text_utf8_valid((const unsigned char *)utf8, BYTES));

  uint16_t units[4] = {0, 0, 0, 0x7777};
  is(zx_text_utf8_to_utf16(utf8, BYTES, units, 0), ZX_TEXT_FULL, 0, 0);
  /* The pair does not fit into the one unit that is left. */
  is(zx_text_utf8_to_utf16(utf8 + 3, 7, units, 2), ZX_TEXT_FULL, 3, 1);
  assert(units[0] == 0x20ac && !units[1] && units[3] == 0x7777);
  char bytes[4] = {0, 0, 0, 0x55};
  is(zx_text_utf16_to_utf8(utf16 + 1, 2, bytes, 3), ZX_TEXT_FULL, 1, 2);
  assert(!bytes[2] && bytes[3] == 0x55);

  invalid("a\x80", 2, ZX_TEXT_INVALID, 1);
  invalid("\xc0\xaf", 2, ZX_TEXT_INVALID, 0);
  invalid("\xe0\x9f\xbf", 3, ZX_TEXT_INVALID, 0);
  invalid("ab\xed\xa0\x80", 5, ZX_TEXT_INVALID, 2);
  invalid("\xf0\x8f\xbf\xbf", 4, ZX_TEXT_INVALID, 0);
  invalid("\xf4\x90\x80\x80", 4, ZX_TEXT_INVALID, 0);
  invalid("\xf5\x80\x80\x80", 4, ZX_TEXT_INVALID, 0);
  invalid("a\xe2\x82", 3, ZX_TEXT_SPLIT, 1);
  invalid("a\xe2(", 3, ZX_TEXT_INVALID, 1);
  invalid("\xf0\x9f\x98", 3, ZX_TEXT_SPLIT, 0);

  static const uint16_t low[] = {0x61, 0xdc00}, high[] = {0xd800, 0x61},
                        cut[] = {0x61, 0xd83d};
  is(zx_text_utf16_to_utf8(low, 2, NULL, 0), ZX_TEXT_INVALID, 1, 1);
  is(zx_text_utf16_to_utf8(high, 2, NULL, 0), ZX_TEXT_INVALID, 0, 0);
  is(zx_text_utf16_to_utf8(cut, 2, NULL, 0), ZX_TEXT_SPLIT, 1, 1);

  size_t count = sizeof(wchar_t) == 2 ? UNITS : POINTS;
  wchar_t wide[UNITS];
  char back[BYTES];
  is(zx_text_utf8_to_wide(utf8, BYTES, NULL, 0), ZX_TEXT_OK, BYTES, count);
  is(zx_text_utf8_to_wide(utf8, BYTES, wide, count), ZX_TEXT_OK, BYTES, count);
  for (size_t i = 0; i < count; i++) {
    assert(wide[i] == (wchar_t)(sizeof(wchar_t) == 2 ? utf16[i] : points[i]));
  }
  is(zx_text_wide_to_utf8(wide, count, back, BYTES), ZX_TEXT_OK, count, BYTES);
  assert(!memcmp(back, utf8, BYTES));
  wide[1] = (wchar_t)0xdc00;
  is(zx_text_wide_to_utf8(wide, count, NULL, 0), ZX_TEXT_INVALID, 1, 1);
  uint32_t scalars[POINTS];
  is(zx_text_utf8_to_utf32(utf8, BYTES, NULL, 0), ZX_TEXT_OK, BYTES, POINTS);
  is(zx_text_utf8_to_utf32(utf8, BYTES, scalars, 3), ZX_TEXT_FULL, 6, 3);
  is(zx_text_utf8_to_utf32(utf8, 9, scalars, POINTS), ZX_TEXT_SPLIT, 6, 3);
  is(zx_text_utf8_to_utf32(utf8, BYTES, scalars, POINTS), ZX_TEXT_OK, BYTES, POINTS);
  for (size_t i = 0; i < POINTS; i++) {
    assert(scalars[i] == points[i]);
  }
  is(zx_text_utf32_to_utf8(scalars, POINTS, NULL, 0), ZX_TEXT_OK, POINTS, BYTES);
  is(zx_text_utf32_to_utf8(scalars, POINTS, back, 9), ZX_TEXT_FULL, 3, 6);
  is(zx_text_utf32_to_utf8(scalars, POINTS, back, BYTES), ZX_TEXT_OK, POINTS, BYTES);
  assert(!memcmp(back, utf8, BYTES));
  scalars[1] = 0xd800;
  is(zx_text_utf32_to_utf8(scalars, POINTS, NULL, 0), ZX_TEXT_INVALID, 1, 1);
  scalars[1] = 0x110000;
  is(zx_text_utf32_to_utf8(scalars, POINTS, NULL, 0), ZX_TEXT_INVALID, 1, 1);
  printf("PASS: text buffers\n");
  return 0;
}
