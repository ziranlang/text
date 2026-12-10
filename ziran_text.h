#ifndef ZIRAN_TEXT_H
#define ZIRAN_TEXT_H

#include <stddef.h>

/* Strict UTF-8 validation. Overlong sequences and surrogate encodings fail. */
int zx_text_utf8_valid(const unsigned char *bytes, size_t length);

#endif
