# C interface

The C interface is a small ABI for passing string data between native code and its callers. It defines the structs and metadata; it does not allocate, copy, or free string storage.

## Headers and CMake

Include the ABI types with:

```c
#include <emex/interop/string.h>
```

When using this repository as a CMake subdirectory, link `OverEngineered::Emex::Interop` to your target. It adds the `include` directory to the include path:

```cmake
add_subdirectory(path/to/OverEngineered.Emex.Interop)
target_link_libraries(my_target PRIVATE OverEngineered::Emex::Interop)
```

## String types

`emex_utf8_string` is a pointer to UTF-8 bytes and a byte length. It is not necessarily null-terminated. `emex_string` carries a pointer, byte length, and 64-bit metadata describing the encoding, ownership, and null termination. Use `emex_string32` when the ABI needs a 32-bit length; its maximum length is `UINT32_MAX` bytes.

A zero-initialized value is an absent UTF-8 `emex_string`. A present empty string has a non-null data pointer and a zero length. Embedded NUL bytes count toward the length like any other byte.

For `emex_string`, the length must be a whole number of code units. The data pointer must be aligned for that encoding. If the null-terminated metadata bit is set, a zero code unit must follow the data at `data[length]`; that terminator is not included in the length. Receivers should validate metadata and the string representation before using a value from across an ABI boundary.

## Example

```c
#include <emex/interop/string.h>

static const char name[] = "Ada";
static const emex_utf8_string value = {
    .data = name,
    .length = sizeof(name) - 1
};
```

The length is `3`, not `4`; the trailing C terminator is not part of this view. Keep `name` alive and unchanged for as long as a caller may read `value`.

`string_metadata.h` defines the encoding and ownership values and the bit layout for `emex_string.metadata`. `BORROWED` is the ownership mode currently supported for producers; `OWNED` and `SHARED` are reserved.
