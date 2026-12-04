#ifndef EMEX_INTEROP_STRING_H
#define EMEX_INTEROP_STRING_H

#include <stddef.h>
#include <stdint.h>

#include <emex/interop/string_metadata.h>

/*
 * UTF-8 string represented by a pointer and byte length.
 *
 * The string is not null-terminated.
 * The structure does not own the pointed-to memory.
 *
 * Absent string: data == NULL and length == 0.
 * Empty string: data != NULL and length == 0.
 *
 * length is measured in bytes.
 */
typedef struct emex_utf8_string
{
    const char* data;
    size_t length;
} emex_utf8_string;

/*
 * Encoding-agnostic string represented by a pointer,
 * 32-bit byte length, and metadata.
 *
 * All representation, encoding, alignment, byte-order,
 * ownership, and null-termination rules are identical
 * to emex_string.
 *
 * Maximum length: UINT32_MAX bytes.
 *
 * Size: 24 bytes on 64-bit, 16 bytes on 32-bit.
 */
typedef struct emex_string32
{
    const void* data;
    uint32_t length;
    uint64_t metadata;
} emex_string32;

   /*
    * Encoding-agnostic string: pointer, byte length, metadata.
    *
    * Absent string: data == NULL && length == 0.
    * Empty string:  data != NULL && length == 0.
    *
    * A string is valid only if all of the following hold:
    * - encoding and ownership are values defined in string_metadata.h;
    * - reserved metadata bits are zero;
    * - data == NULL implies length == 0 and the null-terminated bit is 0;
    * - length is in bytes and is a multiple of the code unit size;
    * - if data != NULL, it is aligned to the code unit size;
    * - if the null-terminated bit is set, a zero code unit follows the
    *   last code unit, at byte offset length; it is not counted in length.
    *
    * Receivers must reject strings that are not valid.
    *
    * A zero-initialized emex_string is a valid absent UTF-8 string.
    *
    * Size: 24 bytes on 64-bit, 16 bytes on 32-bit.
    */
typedef struct emex_string
{
    const void* data;
    size_t length;
    uint64_t metadata;
} emex_string;

/*
 * Compile-time layout checks. A failed check shows up as a negative
 * array size on the typedef named after it.
 */
#define EMEX_STRING_STATIC_ASSERT(name, condition) \
    typedef char emex_string_static_assert_##name[(condition) ? 1 : -1]

EMEX_STRING_STATIC_ASSERT(size_is_pointer_sized,
    sizeof(size_t) == sizeof(void*));

EMEX_STRING_STATIC_ASSERT(data_offset,
    offsetof(emex_string, data) == 0);

EMEX_STRING_STATIC_ASSERT(length_offset,
    offsetof(emex_string, length) == sizeof(void*));

EMEX_STRING_STATIC_ASSERT(metadata_offset,
    offsetof(emex_string, metadata) == 2 * sizeof(void*));

EMEX_STRING_STATIC_ASSERT(struct_size,
    sizeof(emex_string) == 2 * sizeof(void*) + sizeof(uint64_t));

#undef EMEX_STRING_STATIC_ASSERT

#endif
