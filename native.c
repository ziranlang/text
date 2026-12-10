#include "ziran_text.h"
#include "zx/heap.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

void zx_text_markdown_register(ZxRuntime *r);

static const ZxHeap *sequence(const ZxValue *args, size_t count, size_t index, int type,
                              const char *function) {
  if (index >= count || args[index].type != type) {
    zx_error("%s requires %s", function, type == ZX_STRING ? "a string" : "an array");
  }
  return args[index].heap;
}

static int blank(uint16_t unit) {
  return unit == ' ' || unit == '\t';
}

static ZxValue trim(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  const ZxHeap *text = sequence(args, count, 0, ZX_STRING, "text.trim");
  size_t start = 0, end = text->length;
  while (start < end && blank(text->text[start])) {
    start++;
  }
  while (end > start && blank(text->text[end - 1])) {
    end--;
  }
  return zx_string(r, text->text + start, end - start);
}

static uint16_t fold_ascii(uint16_t unit) {
  return unit >= 'A' && unit <= 'Z' ? unit + ('a' - 'A') : unit;
}

static ZxValue equal_ignoring_case(ZxRuntime *r, ZxValue self, const ZxValue *args,
                                   size_t count) {
  (void)r;
  (void)self;
  const ZxHeap *left = sequence(args, count, 0, ZX_STRING, "text.equalIgnoringCase");
  const ZxHeap *right = sequence(args, count, 1, ZX_STRING, "text.equalIgnoringCase");
  if (left->length != right->length) {
    return zx_boolean(0);
  }
  for (size_t at = 0; at < left->length; at++) {
    if (fold_ascii(left->text[at]) != fold_ascii(right->text[at])) {
      return zx_boolean(0);
    }
  }
  return zx_boolean(1);
}

static ZxValue integer(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)r;
  (void)self;
  const ZxHeap *text = sequence(args, count, 0, ZX_STRING, "text.integer");
  int negative = text->length && text->text[0] == '-';
  if (text->length <= (size_t)negative) {
    return zx_number(NAN);
  }
  uint64_t number = 0;
  for (size_t at = negative; at < text->length; at++) {
    unsigned digit = (unsigned)text->text[at] - '0';
    if (digit > 9) {
      return zx_number(NAN);
    }
    number = number * 10 + digit;
    if (number > UINT64_C(9007199254740991)) {
      return zx_number(NAN);
    }
  }
  return zx_number(negative ? -(double)number : (double)number);
}

static ZxValue concat(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  const ZxHeap *parts = sequence(args, count, 0, ZX_ARRAY, "text.concat");
  size_t length = 0;
  for (size_t at = 0; at < parts->length; at++) {
    const ZxHeap *part =
        sequence(parts->items, parts->length, at, ZX_STRING, "text.concat");
    if (part->length > SIZE_MAX / sizeof(uint16_t) - length) {
      zx_error("string size overflow");
    }
    length += part->length;
  }
  uint16_t *text = malloc((length ? length : 1) * sizeof *text);
  if (!text) {
    zx_error("out of memory");
  }
  size_t used = 0;
  for (size_t at = 0; at < parts->length; at++) {
    const ZxHeap *part = parts->items[at].heap;
    memcpy(text + used, part->text, part->length * sizeof *text);
    used += part->length;
  }
  ZxValue result = zx_string(r, text, length);
  free(text);
  return result;
}

static ZxValue choose_text_fit(ZxRuntime *r, ZxValue self, const ZxValue *args,
                               size_t count) {
  (void)self;
  const ZxHeap *sizes = sequence(args, count, 0, ZX_ARRAY, "text.chooseTextFit");
  const ZxHeap *heights = sequence(args, count, 1, ZX_ARRAY, "text.chooseTextFit");
  double maximum = zx_check_number(args, count, 2, "text.chooseTextFit");
  double limit = isnan(maximum) ? maximum : fmax(0, maximum);
  size_t at = 0;
  double natural = zx_check_number(heights->items, heights->length, at, "Math.min");
  while (at + 1 < sizes->length && natural > limit) {
    natural = zx_check_number(heights->items, heights->length, ++at, "Math.min");
  }
  ZxValue keys[] = {zx_utf8(r, "size"), zx_utf8(r, "height"),
                    zx_utf8(r, "naturalHeight")};
  double visible = isnan(limit) || isnan(natural) ? NAN : fmin(limit, natural);
  ZxValue values[] = {at < sizes->length ? sizes->items[at] : zx_void(),
                      zx_number(visible), zx_number(natural)};
  return zx_object(r, keys, values, 3);
}

static ZxValue fill_first(ZxRuntime *r, ZxValue template, double number) {
  const ZxHeap *text = template.heap;
  for (size_t at = 0; at + 1 < text->length; at++) {
    if (text->text[at] == '%' && text->text[at + 1] == 'd') {
      ZxValue prefix = zx_string(r, text->text, at);
      ZxValue suffix = zx_string(r, text->text + at + 2, text->length - at - 2);
      return zx_binary(r, 0, zx_binary(r, 0, prefix, zx_number(number)), suffix);
    }
  }
  return template;
}

static ZxValue filled(ZxRuntime *r, ZxValue self, const ZxValue *args, size_t count) {
  (void)self;
  sequence(args, count, 0, ZX_STRING, "text.filled");
  double first = zx_check_number(args, count, 1, "text.filled");
  double second = zx_optional_number(args, count, 2, 0, "text.filled");
  return fill_first(r, fill_first(r, args[0], first), second);
}

static ZxValue byte_length(ZxRuntime *r, ZxValue self, const ZxValue *args,
                           size_t count) {
  (void)r;
  (void)self;
  const ZxHeap *input = sequence(args, count, 0, ZX_STRING, "text.byteLength");
  size_t length = 0;
  for (size_t at = 0; at < input->length; at++) {
    unsigned unit = input->text[at];
    if (unit < 0x80) {
      length++;
    } else if (unit < 0x800) {
      length += 2;
    } else if (unit >= 0xd800 && unit <= 0xdbff && at + 1 < input->length &&
               input->text[at + 1] >= 0xdc00 && input->text[at + 1] <= 0xdfff) {
      length += 4;
      at++;
    } else {
      length += 3;
    }
  }
  return zx_number((double)length);
}

static ZxValue encode_utf8(ZxRuntime *r, ZxValue self, const ZxValue *args,
                           size_t count) {
  (void)self;
  sequence(args, count, 0, ZX_STRING, "text.encodeUtf8");
  size_t length;
  char *bytes = zx_to_utf8_bytes(r, args[0], &length);
  ZxValue result = zx_heap_value(r, ZX_ARRAY, length);
  for (size_t at = 0; at < length; at++) {
    result.heap->items[at] =
        (ZxValue){.type = ZX_NUMBER, .number = (unsigned char)bytes[at]};
  }
  free(bytes);
  return result;
}

static unsigned continuation_count(unsigned lead) {
  if (lead >= 0xc2 && lead <= 0xdf) {
    return 1;
  }
  if (lead >= 0xe0 && lead <= 0xef) {
    return 2;
  }
  if (lead >= 0xf0 && lead <= 0xf4) {
    return 3;
  }
  return 0;
}

static int valid_scalar(unsigned code, unsigned count) {
  static const unsigned minimum[] = {0, 0x80, 0x800, 0x10000};
  return code >= minimum[count] && code <= 0x10ffff && (code < 0xd800 || code > 0xdfff);
}

int zx_text_utf8_valid(const unsigned char *bytes, size_t length) {
  for (size_t at = 0; at < length;) {
    unsigned code = bytes[at++];
    if (code < 0x80) {
      continue;
    }
    unsigned following = continuation_count(code);
    if (!following || following > length - at) {
      return 0;
    }
    code &= 0x7f >> (following + 1);
    for (unsigned i = 0; i < following; i++) {
      unsigned next = bytes[at++];
      if (next < 0x80 || next > 0xbf) {
        return 0;
      }
      code = (code << 6) | (next & 0x3f);
    }
    if (!valid_scalar(code, following)) {
      return 0;
    }
  }
  return 1;
}

static int octet(ZxValue value) {
  if (value.type != ZX_NUMBER || !(value.number >= 0 && value.number <= 255)) {
    return -1;
  }
  int integer = (int)value.number;
  return value.number == integer ? integer : -1;
}

static ZxValue decode_utf8(ZxRuntime *r, ZxValue self, const ZxValue *args,
                           size_t count) {
  (void)self;
  const ZxHeap *input = sequence(args, count, 0, ZX_ARRAY, "text.decodeUtf8");
  ZxValue result = zx_heap_value(r, ZX_STRING, input->length);
  size_t length = 0;
  for (size_t at = 0; at < input->length;) {
    int first = octet(input->items[at++]);
    if (first < 0) {
      return zx_void();
    }
    unsigned code = (unsigned)first;
    if (code >= 0x80) {
      unsigned following = continuation_count(code);
      if (!following || following > input->length - at) {
        return zx_void();
      }
      code &= 0x7f >> (following + 1);
      for (unsigned i = 0; i < following; i++) {
        int next = octet(input->items[at++]);
        if (next < 0x80 || next > 0xbf) {
          return zx_void();
        }
        code = (code << 6) | (unsigned)(next & 0x3f);
      }
      if (!valid_scalar(code, following)) {
        return zx_void();
      }
    }
    if (code > 0xffff) {
      code -= 0x10000;
      result.heap->text[length++] = (uint16_t)(0xd800 | (code >> 10));
      code = 0xdc00 | (code & 0x3ff);
    }
    result.heap->text[length++] = (uint16_t)code;
  }
  result.heap->length = length;
  return result;
}

void zx_text_register(ZxRuntime *r, void *host) {
  (void)host;
  zx_register_native(r, "text.trim", trim);
  zx_register_native(r, "text.equalIgnoringCase", equal_ignoring_case);
  zx_register_native(r, "text.integer", integer);
  zx_register_native(r, "text.concat", concat);
  zx_register_native(r, "text.chooseTextFit", choose_text_fit);
  zx_register_native(r, "text.filled", filled);
  zx_register_native(r, "text.byteLength", byte_length);
  zx_register_native(r, "text.encodeUtf8", encode_utf8);
  zx_register_native(r, "text.decodeUtf8", decode_utf8);
  zx_text_markdown_register(r);
}
