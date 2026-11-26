#pragma once

#include <stddef.h>

/*
 * UTF-8 string represented by a pointer and byte length.
 *
 * The string is not null-terminated.
 * The structure does not own the pointed-to memory.
 *
 * Absent string: data == NULL and length == 0.
 * Empty string: data != NULL and length == 0.
 */
typedef struct emex_utf8_string {
    const char* data;
    size_t length;
} emex_utf8_string;
