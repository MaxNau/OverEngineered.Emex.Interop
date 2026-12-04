#ifndef EMEX_INTEROP_STRING_METADATA_H
#define EMEX_INTEROP_STRING_METADATA_H

#include <stdint.h>

/*
 * Encoding identifiers.
 *
 * UTF-8:  1-byte code units.
 * UTF-16: 2-byte code units, native byte order.
 * UTF-32: 4-byte code units, native byte order.
 *
 * Any other value is invalid.
 */
#define EMEX_ENCODING_UTF8  0u
#define EMEX_ENCODING_UTF16 1u
#define EMEX_ENCODING_UTF32 2u

/*
 * Ownership identifiers.
 *
 * BORROWED: the receiver may read the data only for the duration of
 *           the call it was passed to, and must not free it.
 * OWNED, SHARED: reserved until a release mechanism is defined.
 *                Until then, producers must emit BORROWED.
 *
 * Any other value is invalid.
 */
#define EMEX_STRING_OWNERSHIP_BORROWED 0u
#define EMEX_STRING_OWNERSHIP_OWNED    1u
#define EMEX_STRING_OWNERSHIP_SHARED   2u

/*
 * Metadata layout. Read a field as (metadata & MASK) >> SHIFT.
 * Shifts and widths are the source definitions; masks are derived from them.
 */
#define EMEX_STRING_ENCODING_SHIFT         0u
#define EMEX_STRING_ENCODING_WIDTH         8u
#define EMEX_STRING_OWNERSHIP_SHIFT        8u
#define EMEX_STRING_OWNERSHIP_WIDTH        2u
#define EMEX_STRING_NULL_TERMINATED_SHIFT  10u
#define EMEX_STRING_NULL_TERMINATED_WIDTH  1u
#define EMEX_STRING_RESERVED_SHIFT         11u
#define EMEX_STRING_RESERVED_WIDTH         53u

#define EMEX_STRING_METADATA_FIELD_MASK(width, shift) \
    (((UINT64_C(1) << (width)) - UINT64_C(1)) << (shift))

#define EMEX_STRING_ENCODING_MASK \
    EMEX_STRING_METADATA_FIELD_MASK(EMEX_STRING_ENCODING_WIDTH, EMEX_STRING_ENCODING_SHIFT)
#define EMEX_STRING_OWNERSHIP_MASK \
    EMEX_STRING_METADATA_FIELD_MASK(EMEX_STRING_OWNERSHIP_WIDTH, EMEX_STRING_OWNERSHIP_SHIFT)
#define EMEX_STRING_NULL_TERMINATED_MASK \
    EMEX_STRING_METADATA_FIELD_MASK(EMEX_STRING_NULL_TERMINATED_WIDTH, EMEX_STRING_NULL_TERMINATED_SHIFT)
#define EMEX_STRING_RESERVED_MASK \
    EMEX_STRING_METADATA_FIELD_MASK(EMEX_STRING_RESERVED_WIDTH, EMEX_STRING_RESERVED_SHIFT)

#define EMEX_STRING_METADATA_STATIC_ASSERT(name, condition) \
    typedef char emex_string_metadata_static_assert_##name[(condition) ? 1 : -1]

EMEX_STRING_METADATA_STATIC_ASSERT(fields_are_disjoint,
    (EMEX_STRING_ENCODING_MASK & EMEX_STRING_OWNERSHIP_MASK) == 0 &&
    ((EMEX_STRING_ENCODING_MASK | EMEX_STRING_OWNERSHIP_MASK) &
        EMEX_STRING_NULL_TERMINATED_MASK) == 0 &&
    ((EMEX_STRING_ENCODING_MASK | EMEX_STRING_OWNERSHIP_MASK |
        EMEX_STRING_NULL_TERMINATED_MASK) & EMEX_STRING_RESERVED_MASK) == 0);

EMEX_STRING_METADATA_STATIC_ASSERT(fields_cover_all_bits,
    (EMEX_STRING_ENCODING_MASK | EMEX_STRING_OWNERSHIP_MASK |
        EMEX_STRING_NULL_TERMINATED_MASK | EMEX_STRING_RESERVED_MASK) == UINT64_MAX);

#undef EMEX_STRING_METADATA_STATIC_ASSERT

#endif
