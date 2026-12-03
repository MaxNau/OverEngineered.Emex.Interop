
#pragma once

#include <stddef.h>
#include <stdint.h>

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
 * Supported string encodings.
 *
 * UTF-8:  1-byte code units.
 * UTF-16: 2-byte code units.
 * UTF-32: 4-byte code units.
 *
 * UTF-16 and UTF-32 use native byte order.
 */
#define EMEX_ENCODING_UTF8  0u
#define EMEX_ENCODING_UTF16 1u
#define EMEX_ENCODING_UTF32 2u

 /*
  * Maximum byte length of an emex_string32.
  */
#define EMEX_STRING32_MAX_LENGTH UINT32_MAX

  /*
   * Encoding-agnostic string represented by a pointer and
   * pointer-sized byte length.
   *
   * The string is not null-terminated.
   * The structure does not own the pointed-to memory.
   *
   * length is measured in bytes for every encoding.
   *
   * UTF-16 and UTF-32 data must be aligned for their code
   * unit size, and length must be a multiple of that size.
   *
   * UTF-16 and UTF-32 use native byte order.
   *
   * Absent string: data == NULL && length == 0.
   * Empty string: data != NULL && length == 0.
   *
   * Unknown encoding values are invalid.
   *
   * Size: 24 bytes on 64-bit, 12 bytes on 32-bit.
   */
typedef struct emex_string
{
    const void* data;
    size_t length;
    uint8_t encoding;
} emex_string;

/*
 * Encoding-agnostic string represented by a pointer and
 * 32-bit byte length.
 *
 * All representation, encoding, alignment, byte-order,
 * ownership, and nullability rules are identical to emex_string.
 *
 * Maximum length: UINT32_MAX bytes.
 *
 * Size: 16 bytes on 64-bit, 12 bytes on 32-bit.
 */
typedef struct emex_string32
{
    const void* data;
    uint32_t length;
    uint8_t encoding;
} emex_string32;
