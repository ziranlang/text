#ifndef ZIRAN_TEXT_URI_H
#define ZIRAN_TEXT_URI_H
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Borrowed ranges in a URI reference. A missing delimiter and an explicitly
 * empty component have distinct representations. No decoding or I/O. */
typedef struct {
  size_t scheme_len, authority, authority_len, path, path_len;
  size_t query, query_len, fragment, fragment_len;
} ZiranUri;

static inline int ziran_uri_alpha(unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* Authority, query and fragment offsets are zero when absent. */
static inline void ziran_uri_split(const char *s, size_t n, int fragments,
                                   ZiranUri *u) {
  memset(u, 0, sizeof(*u));
  size_t i = 0;
  if (n && ziran_uri_alpha(s[0])) {
    size_t k = 1;
    while (k < n && (ziran_uri_alpha(s[k]) || (s[k] >= '0' && s[k] <= '9') ||
                     s[k] == '+' || s[k] == '-' || s[k] == '.')) {
      k++;
    }
    if (k < n && s[k] == ':') {
      u->scheme_len = k;
      i = k + 1;
    }
  }
  if (n - i >= 2 && s[i] == '/' && s[i + 1] == '/') {
    i += 2;
    u->authority = i;
    while (i < n && s[i] != '/' && s[i] != '?' && s[i] != '#') {
      i++;
    }
    u->authority_len = i - u->authority;
  }
  u->path = i;
  while (i < n && s[i] != '?' && (!fragments || s[i] != '#')) {
    i++;
  }
  u->path_len = i - u->path;
  if (i < n && s[i] == '?') {
    u->query = ++i;
    while (i < n && (!fragments || s[i] != '#')) {
      i++;
    }
    u->query_len = i - u->query;
  }
  if (i < n) {
    u->fragment = i + 1;
    u->fragment_len = n - u->fragment;
  }
}

enum { ZIRAN_URI_COLLAPSE_RELATIVE = 1, ZIRAN_URI_POP_ROOT = 2 };

/* Merge a reference path with the base directory and remove dot segments.
 * One caller-owned allocation. Backtracking visits only bytes being removed.
 * Preserve repeated slashes in absolute paths. The caller chooses whether to
 * coalesce interior empty segments in relative references and whether a parent
 * segment can consume the initial empty segment of a path without authority. */
static inline char *ziran_uri_merge_path(const char *base, const char *ref,
                                         int authority, int flags) {
  int relative = ref[0] != '/';
  const char *slash = relative ? strrchr(base, '/') : NULL;
  size_t prefix = slash ? (size_t)(slash - base + 1) : 0;
  size_t len = strlen(ref);
  if (len > SIZE_MAX - 3 || prefix > SIZE_MAX - 3 - len) {
    return NULL;
  }
  char *out = malloc(prefix + len + 3);
  if (!out) {
    return NULL;
  }
  if (prefix) {
    memcpy(out, base, prefix);
  } else if (relative && authority) {
    out[prefix++] = '/';
  }
  memcpy(out + prefix, ref, len + 1);
  size_t n = prefix + len, root = out[0] == '/', pos = root, start = root;
  while (start < n) {
    size_t end = start;
    while (end < n && out[end] != '/') {
      end++;
    }
    size_t size = end - start;
    if (size == 2 && out[start] == '.' && out[start + 1] == '.') {
      if (pos > root) {
        pos--;
        while (pos > root && out[pos - 1] != '/') {
          pos--;
        }
      } else if (!authority && (flags & ZIRAN_URI_POP_ROOT)) {
        pos = root = 0;
      }
    } else if (!(size == 1 && out[start] == '.') &&
               !(size == 0 && relative && (flags & ZIRAN_URI_COLLAPSE_RELATIVE))) {
      if (pos != start && size) {
        memmove(out + pos, out + start, size);
      }
      pos += size;
      if (end < n) {
        out[pos++] = '/';
      }
    }
    start = end + 1;
  }
  out[pos] = 0;
  return out;
}
#endif
