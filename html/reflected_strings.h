/* Static URL and autocomplete getters borrow their canonical spelling from the
   parsed document. Never change the attribute used by getAttribute/serialization. */
static const Reflection urls[] = {
    {"a area base link", "href", NULL},
    {"audio embed frame iframe img input script source track video", "src", NULL},
    {"blockquote del ins q", "cite", NULL},
    {"frame iframe img", "longDesc", "longdesc"},
    {"button input", "formAction", NULL},
    {"form", "action", NULL},
    {"object", "data", NULL},
    {"video", "poster", NULL}};

static int dot_segment(const char *segment, size_t size) {
  int dots = 0;
  while (size && dots < 2) {
    size_t width = 0;
    if (*segment == '.') {
      width = 1;
    } else if (size >= 3 && segment[0] == '%' && segment[1] == '2' &&
               html_ascii_lower(segment[2]) == 'e') {
      width = 3;
    } else {
      return 0;
    }
    ++dots;
    segment += width;
    size -= width;
  }
  return size ? 0 : dots;
}

static char *escape_bytes(char *out, const char *from, const char *to,
                          const char *encode) {
  static const char hex[] = "0123456789ABCDEF";
  for (; from != to; ++from) {
    unsigned char c = *from;
    if (c <= 0x20 || c > 0x7e || strchr(encode, c)) {
      *out++ = '%';
      *out++ = hex[c >> 4];
      *out++ = hex[c & 15];
    } else {
      *out++ = c;
    }
  }
  return out;
}

/* WHATWG URL, userinfo percent-encode set. A setter receives unparsed
 * bytes, so delimiters such as '/' and '?' must also be escaped. */
static const char userinfo_reserved[] = "\"#<>?`{}^/:;=@[\\]|";

ZIRAN_HTML_API int html_url_set_userinfo(const char *url, int password,
                                         const char *value, size_t length,
                                         char **result) {
  *result = NULL;
  const char *colon = strchr(url, ':');
  if (!colon || strncmp(colon, "://", 3) || !strncmp(url, "file:", 5)) {
    return 0;
  }
  const char *start = colon + 3;
  const char *end = start + strcspn(start, "/?#");
  const char *at = memchr(start, '@', end - start);
  const char *host = at ? at + 1 : start;
  if (host == end) {
    return 0;
  }
  const char *stop = at ? at : start;
  const char *sep = memchr(start, ':', stop - start);
  size_t user_size = (size_t)((sep ? sep : stop) - start);
  size_t pass_size = sep ? (size_t)(stop - sep - 1) : 0;
  size_t size = strlen(url);
  if (size > SIZE_MAX - 3 || length > (SIZE_MAX - 3 - size) / 3) {
    return -1;
  }
  char *out = malloc(size + 3 * length + 3);
  if (!out) {
    return -1;
  }
  memcpy(out, url, start - url);
  char *user = out + (start - url), *p = user;
  if (password) {
    memcpy(p, start, user_size);
    p += user_size;
    if (length) {
      *p++ = ':';
      p = escape_bytes(p, value, value + length, userinfo_reserved);
    }
  } else {
    p = escape_bytes(p, value, value + length, userinfo_reserved);
    if (pass_size) {
      memcpy(p, sep, pass_size + 1);
      p += pass_size + 1;
    }
  }
  if (p != user) {
    *p++ = '@';
  }
  strcpy(p, host);
  *result = out;
  return 1;
}

/* Hierarchical module URLs and network URLs share path normalization. */
static void write_url_path(char *out, const char *path, const char *end) {
  char *root = out;
  if (*path == '/' || *path == '\\') {
    ++path;
  }
  for (;;) {
    const char *delimiter = path + strcspn(path, "/\\?#");
    int more = *delimiter == '/' || *delimiter == '\\';
    int dots = dot_segment(path, (size_t)(delimiter - path));
    if (dots == 2 && out > root) {
      do {
        --out;
      } while (out > root && *out != '/');
    }
    if (!dots || !more) {
      *out++ = '/';
    }
    if (!dots) {
      out = escape_bytes(out, path, delimiter, "\"<>`{}^");
    }
    path = delimiter;
    if (!more) {
      break;
    }
    ++path;
  }
  if (*path == '?') {
    const char *fragment = path + strcspn(path, "#");
    out = escape_bytes(out, path, fragment, "\"<>'");
    path = fragment;
  }
  if (*path == '#') {
    out = escape_bytes(out, path, end, "\"<>`");
  }
  *out = 0;
}

/* The standalone parser has no document address. Resolve absolute network
   URLs with ASCII hosts, leaving unresolvable references in their source form. */
static const char *network_url(HtmlParser *parser, const char *input) {
  const char *first = input;
  while (*first && (unsigned char)*first <= 32) {
    ++first;
  }
  size_t length = strlen(first);
  while (length && (unsigned char)first[length - 1] <= 32) {
    --length;
  }
  if (length > (SIZE_MAX - 4) / 3) {
    longjmp(parser->allocation_failure, 1);
  }
  char *address = html_copy(parser, first, length);
  char *end = address;
  for (char *p = address; *p; ++p) {
    if (*p != '\t' && *p != '\n' && *p != '\r') {
      *end++ = *p;
    }
  }
  *end = 0;
  char *colon = strchr(address, ':');
  if (!colon || strncmp(colon, "://", 3)) {
    return input;
  }
  for (char *p = address; p != colon; ++p) {
    *p = html_ascii_lower(*p);
  }
  *colon = 0;
  int standard = !strcmp(address, "https") || !strcmp(address, "wss") ? 443
                 : !strcmp(address, "http") || !strcmp(address, "ws") ? 80
                 : !strcmp(address, "ftp")                            ? 21
                                                                      : 0;
  if (!standard) {
    return input;
  }
  *colon = ':';
  char *host = colon + 3;
  char *path = host + strcspn(host, "/\\?#");
  /* Only the last @ terminates userinfo. Earlier ones are percent-encoded
   * along with reserved characters in the username and password. */
  char *userinfo = host;
  for (char *p = host; p != path; ++p) {
    if (*p == '@') {
      host = p + 1;
    }
  }
  char *port = path;
  for (char *p = host; p != path; ++p) {
    if (*p == ':') {
      port = p;
      break;
    }
    if ((unsigned char)*p <= 32 || (unsigned char)*p >= 127 || strchr("%@[]<>^|", *p)) {
      return input;
    }
    *p = html_ascii_lower(*p);
  }
  if (host == port) {
    return input;
  }
  char *url = html_allocate(parser, length * 3 + 4);
  memcpy(url, address, userinfo - address);
  char *out = url + (userinfo - address);
  if (host != userinfo) {
    char *last = host - 1, *password = memchr(userinfo, ':', last - userinfo);
    char *before = out;
    out = escape_bytes(out, userinfo, password ? password : last, userinfo_reserved);
    if (password && password + 1 < last) {
      *out++ = ':';
      out = escape_bytes(out, password + 1, last, userinfo_reserved);
    }
    if (out != before) {
      *out++ = '@';
    }
  }
  memcpy(out, host, port - host);
  out += port - host;
  if (port != path && port + 1 != path) {
    unsigned number = 0;
    for (char *p = port + 1; p != path; ++p) {
      if (*p < '0' || *p > '9') {
        return input;
      }
      number = number * 10 + (unsigned)(*p - '0');
      if (number > 65535) {
        return input;
      }
    }
    if (number != (unsigned)standard) {
      out += sprintf(out, ":%u", number);
    }
  }
  write_url_path(out, path, end);
  return url;
}

static const char *autocomplete(HtmlParser *parser, const char *input, int hidden) {
  static const char fields[] =
      "name honorific-prefix given-name additional-name family-name honorific-suffix "
      "nickname username new-password current-password one-time-code "
      "organization-title organization street-address address-line1 address-line2 "
      "address-line3 address-level4 address-level3 address-level2 address-level1 "
      "country country-name postal-code cc-name cc-given-name cc-additional-name "
      "cc-family-name cc-number cc-exp cc-exp-month cc-exp-year cc-csc cc-type "
      "transaction-currency transaction-amount language bday bday-day bday-month "
      "bday-year sex url photo";
  static const char contact[] =
      "tel tel-country-code tel-national tel-area-code tel-local tel-local-prefix "
      "tel-local-suffix tel-extension email impp";
  char *text = html_allocate(parser, strlen(input) + 1), *p = text;
  char *tokens[5];
  size_t count = 0;
  while (*input) {
    while (html_space(*input)) {
      ++input;
    }
    if (!*input) {
      break;
    }
    if (count == 5) {
      return "";
    }
    tokens[count++] = p;
    while (*input && !html_space(*input)) {
      *p++ = html_ascii_lower(*input++);
    }
    *p++ = 0;
  }
  if (!count) {
    return "";
  }
  if (count == 1 && applies("on off", text)) {
    return hidden ? "" : text;
  }
  size_t i = count;
  if (!strcmp(tokens[i - 1], "webauthn")) {
    --i;
  }
  if (i) {
    const char *field = tokens[--i];
    if (applies(contact, field)) {
      if (i && applies("home work mobile fax pager", tokens[i - 1])) {
        --i;
      }
    } else if (!applies(fields, field)) {
      return "";
    }
    if (i && applies("shipping billing", tokens[i - 1])) {
      --i;
    }
    if (i && !strncmp(tokens[i - 1], "section-", 8)) {
      --i;
    }
    if (i) {
      return "";
    }
  }
  for (i = 1; i < count; i++) {
    tokens[i][-1] = ' ';
  }
  return text;
}

static void prepare_attribute(HtmlParser *parser, const char *tag,
                              HtmlAttribute *attribute) {
  for (size_t i = 0; i < sizeof urls / sizeof *urls; i++) {
    if (html_ascii_equal(attribute->name, urls[i].property) &&
        applies(urls[i].elements, tag)) {
      attribute->reflected = network_url(parser, attribute->value);
      return;
    }
  }
}

ZIRAN_HTML_API void html_prepare_attributes(HtmlParser *parser, const char *tag,
                                            HtmlAttribute *attributes) {
  HtmlAttribute *completion = NULL;
  int hidden = 0;
  for (HtmlAttribute *a = attributes; a; a = (HtmlAttribute *)a->next) {
    if (!strcmp(a->name, "autocomplete")) {
      completion = a;
    }
    if (!strcmp(tag, "input") && !strcmp(a->name, "type")) {
      hidden = html_ascii_equal(a->value, "hidden");
    }
    prepare_attribute(parser, tag, a);
  }
  if (completion && applies("input select textarea", tag)) {
    completion->reflected = autocomplete(parser, completion->value, hidden);
  }
}
