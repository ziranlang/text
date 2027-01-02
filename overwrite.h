#ifndef ZIRAN_TEXT_OVERWRITE_H
#define ZIRAN_TEXT_OVERWRITE_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* A stack of overwritten UTF-8 slices. Each trailer follows the original
 * bytes so backspace and suffix validation need no index or per-edit heap
 * allocation. memcpy permits unaligned trailers. Zero initialize before use. */
typedef struct {
  unsigned char *data;
  size_t used, capacity;
} ZxOverwrite;

typedef struct {
  size_t before, start, inserted, original;
} ZxOverwriteStep;

static inline void zx_overwrite_free(ZxOverwrite *log) {
  free(log->data);
  *log = (ZxOverwrite){0};
}

/* original must not alias the log. Failure leaves all prior steps intact. */
static inline int zx_overwrite_push(ZxOverwrite *log, size_t before, size_t start,
                                    size_t inserted, const void *original, size_t len) {
  ZxOverwriteStep step = {before, start, inserted, len};
  if (inserted > SIZE_MAX - start || len > SIZE_MAX - sizeof step ||
      log->used > SIZE_MAX - sizeof step - len) return 0;
  size_t need = log->used + len + sizeof step;
  if (need > log->capacity) {
    size_t cap = log->capacity ? log->capacity : 128;
    while (cap < need) cap = cap > SIZE_MAX / 2 ? need : cap * 2;
    void *data = realloc(log->data, cap);
    if (!data) return 0;
    log->data = data;
    log->capacity = cap;
  }
  if (len) memcpy(log->data + log->used, original, len);
  memcpy(log->data + need - sizeof step, &step, sizeof step);
  log->used = need;
  return 1;
}

static inline ZxOverwriteStep zx_overwrite_read(const ZxOverwrite *log, size_t end) {
  ZxOverwriteStep step;
  memcpy(&step, log->data + end - sizeof step, sizeof step);
  return step;
}

/* A moved cursor invalidates recovery. The returned bytes are borrowed
 * through the next mutation and need not be NUL terminated. */
static inline const unsigned char *zx_overwrite_pop(ZxOverwrite *log, size_t cursor,
                                                   ZxOverwriteStep *out) {
  if (!log->used) return NULL;
  *out = zx_overwrite_read(log, log->used);
  if (out->start + out->inserted != cursor) {
    log->used = 0;
    return NULL;
  }
  log->used -= sizeof *out + out->original;
  return log->data + log->used;
}

/* Validate the entire suffix before editing. A skipped read-only element
 * breaks continuity even if its end coincides with the next edit. */
static inline int zx_overwrite_contiguous(const ZxOverwrite *log, size_t cursor,
                                          size_t start) {
  for (size_t end = log->used; end;) {
    ZxOverwriteStep step = zx_overwrite_read(log, end);
    if (step.start < start) break;
    if (step.start + step.inserted != cursor || step.before != step.start) return 0;
    cursor = step.start;
    end -= sizeof step + step.original;
  }
  return cursor == start;
}

/* Removing a just-typed prefix still leaves its original text recoverable. */
static inline int zx_overwrite_absorb(ZxOverwrite *log, size_t len) {
  if (!log->used) return 0;
  ZxOverwriteStep step = zx_overwrite_read(log, log->used);
  if (step.before || step.start || step.inserted != len) return 0;
  step.inserted = 0;
  memcpy(log->data + log->used - sizeof step, &step, sizeof step);
  return 1;
}
#endif
