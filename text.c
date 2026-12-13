#include "value.h"
#include "ziran_text.h"

static int blank(unsigned unit) {
  return unit == ' ' || unit == '\t';
}

static unsigned code_at(zx_value text, double index) {
  return (unsigned)zxv_char_code(text, index);
}

zx_value zx_text_trim(zx_value text) {
  require_string(text, "text.trim requires a string");
  double start = 0, end = zxv_length(text);
  while (start < end && blank(code_at(text, start))) {
    start++;
  }
  while (end > start && blank(code_at(text, end - 1))) {
    end--;
  }
  return text_slice(text, start, end);
}

zx_value zx_text_equal_ignoring_case(zx_value left, zx_value right) {
  require_string(left, "text.equalIgnoringCase requires a string");
  require_string(right, "text.equalIgnoringCase requires a string");
  double length = zxv_length(left);
  if (length != zxv_length(right)) {
    return zxv_boolean(0);
  }
  for (double at = 0; at < length; at++) {
    if (zx_text_fold_ascii(code_at(left, at)) !=
        zx_text_fold_ascii(code_at(right, at))) {
      return zxv_boolean(0);
    }
  }
  return zxv_boolean(1);
}

zx_value zx_text_integer(zx_value text) {
  require_string(text, "text.integer requires a string");
  double length = zxv_length(text);
  int negative = length > 0 && code_at(text, 0) == '-';
  if (length <= negative) {
    return zxv_number(0.0 / 0.0);
  }
  uint64_t number = 0;
  for (double at = negative; at < length; at++) {
    unsigned digit = code_at(text, at) - '0';
    if (digit > 9) {
      return zxv_number(0.0 / 0.0);
    }
    number = number * 10 + digit;
    if (number > UINT64_C(9007199254740991)) {
      return zxv_number(0.0 / 0.0);
    }
  }
  return zxv_number(negative ? -(double)number : (double)number);
}

zx_value zx_text_concat(zx_value parts) {
  require_array(parts, "text.concat requires an array");
  double count = zxv_length(parts);
  for (double at = 0; at < count; at++) {
    require_string(zxv_get(parts, zxv_number(at)), "text.concat requires a string");
  }
  return join_parts(parts, 0, count);
}

static double height_at(zx_value heights, double index) {
  zx_value height = zxv_get(heights, zxv_number(index));
  if (zxv_is_number(height)) {
    return zxv_as_number(height);
  }
  zx_value prefix =
      zxv_concat(zxv_string("bad argument #"), zxv_to_string(zxv_number(index + 1)));
  prefix = zxv_concat(prefix, zxv_string(" to 'Math.min' (number expected, got "));
  number_error(height, prefix);
  return 0;
}

zx_value zx_text_choose_fit(zx_value sizes, zx_value heights, zx_value maximum) {
  require_array(sizes, "text.chooseTextFit requires an array");
  require_array(heights, "text.chooseTextFit requires an array");
  double limit = checked_number(
      maximum, "bad argument #3 to 'text.chooseTextFit' (number expected, got ");
  if (limit <= 0) {
    limit = 0;
  }
  double at = 0, count = zxv_length(sizes);
  double natural = height_at(heights, at);
  while (at + 1 < count && natural > limit) {
    natural = height_at(heights, ++at);
  }
  double visible = limit != limit || natural != natural ? 0.0 / 0.0
                   : natural <= limit                   ? natural
                                                        : limit;
  zx_value result = zxv_object();
  zxv_set(result, zxv_string("size"), zxv_get(sizes, zxv_number(at)));
  zxv_set(result, zxv_string("height"), zxv_number(visible));
  zxv_set(result, zxv_string("naturalHeight"), zxv_number(natural));
  return result;
}

static zx_value fill_first(zx_value text, double number) {
  double length = zxv_length(text);
  for (double at = 0; at + 1 < length; at++) {
    if (code_at(text, at) == '%' && code_at(text, at + 1) == 'd') {
      zx_value prefix = text_slice(text, 0, at);
      zx_value suffix = text_slice(text, at + 2, length);
      return zxv_concat(zxv_concat(prefix, zxv_to_string(zxv_number(number))), suffix);
    }
  }
  return text;
}

zx_value zx_text_filled(zx_value text, zx_value first, zx_value second) {
  require_string(text, "text.filled requires a string");
  double a =
      checked_number(first, "bad argument #2 to 'text.filled' (number expected, got ");
  double b = 0;
  if (!zxv_equal(second, zxv_undefined()) && !zxv_equal(second, zxv_null())) {
    b = checked_number(second,
                       "bad argument #3 to 'text.filled' (number expected, got ");
  }
  return fill_first(fill_first(text, a), b);
}

static unsigned utf16_scalar(zx_value text, double *at, double length) {
  unsigned code = code_at(text, (*at)++);
  if (code >= 0xd800 && code <= 0xdfff) {
    unsigned next = *at < length ? code_at(text, *at) : 0;
    if (code <= 0xdbff && next >= 0xdc00 && next <= 0xdfff) {
      code = 0x10000 + ((code - 0xd800) << 10) + (next - 0xdc00);
      (*at)++;
    } else {
      code = 0xfffd;
    }
  }
  return code;
}

static size_t utf8_width(unsigned code) {
  return code < 0x80 ? 1 : code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
}

static size_t utf8_sequence(unsigned code, unsigned char *out) {
  if (code < 0x80) {
    out[0] = (unsigned char)code;
    return 1;
  }
  size_t width = utf8_width(code);
  for (size_t i = width - 1; i > 0; i--) {
    out[i] = (unsigned char)(0x80 | (code & 63));
    code >>= 6;
  }
  out[0] = (unsigned char)(((0xffu << (8 - width)) & 0xffu) | code);
  return width;
}

zx_value zx_text_byte_length(zx_value text) {
  require_string(text, "text.byteLength requires a string");
  /* Start with one byte per UTF-16 unit. Only non-ASCII input needs
   * extra bytes. A valid pair takes four bytes, a lone surrogate three. */
  double length = zxv_length(text), count = length;
  for (double at = 0; at < length; at++) {
    double unit = zxv_char_code(text, at);
    if (unit < 128) {
      continue;
    }
    if (unit < 2048) {
      count++;
      continue;
    }
    count += 2;
    if (unit >= 0xd800 && unit <= 0xdbff && at + 1 < length) {
      double next = zxv_char_code(text, at + 1);
      if (next >= 0xdc00 && next <= 0xdfff) {
        at++;
      }
    }
  }
  return zxv_number(count);
}

zx_value zx_text_encode_utf8(zx_value text) {
  require_string(text, "text.encodeUtf8 requires a string");
  zx_value result = zxv_array();
  double length = zxv_length(text), out = 0;
  for (double at = 0; at < length;) {
    double unit = zxv_char_code(text, at);
    if (unit < 128) {
      zxv_set(result, zxv_number(out++), zxv_number(unit));
      at++;
      continue;
    }
    unsigned char bytes[4];
    size_t count = utf8_sequence(utf16_scalar(text, &at, length), bytes);
    for (size_t i = 0; i < count; i++) {
      zxv_set(result, zxv_number(out++), zxv_number(bytes[i]));
    }
  }
  return result;
}

static int octet(zx_value array, double index) {
  zx_value item = zxv_get(array, zxv_number(index));
  if (!zxv_is_number(item)) {
    return -1;
  }
  double value = zxv_as_number(item);
  if (!(value >= 0 && value <= 255 && floor(value) == value)) {
    return -1;
  }
  return (int)value;
}

zx_value zx_text_decode_utf8(zx_value bytes) {
  require_array(bytes, "text.decodeUtf8 requires an array");
  zx_value chunks = zxv_array();
  zx_value chunk = zxv_string("");
  double length = zxv_length(bytes);
  unsigned units = 0;
  for (double at = 0; at < length;) {
    int first = octet(bytes, at++);
    if (first < 0) {
      return zxv_undefined();
    }
    unsigned code = (unsigned)first;
    if (code >= 0x80) {
      unsigned following = zx_text_continuation_count(code);
      if (!following || following > length - at) {
        return zxv_undefined();
      }
      code &= 0x7f >> (following + 1);
      for (unsigned i = 0; i < following; i++) {
        int next = octet(bytes, at++);
        if (next < 0x80 || next > 0xbf) {
          return zxv_undefined();
        }
        code = (code << 6) | (unsigned)(next & 0x3f);
      }
      if (!zx_text_valid_scalar(code, following)) {
        return zxv_undefined();
      }
    }
    if (code > 0xffff) {
      code -= 0x10000;
      chunk = zxv_concat(chunk, zxv_char(0xd800 | (code >> 10)));
      code = 0xdc00 | (code & 0x3ff);
      units++;
    }
    chunk = zxv_concat(chunk, zxv_char(code));
    if (++units >= 64) {
      push(chunks, chunk);
      chunk = zxv_string("");
      units = 0;
    }
  }
  push(chunks, chunk);
  return join_parts(chunks, 0, zxv_length(chunks));
}
