# C++ string helpers

The C++ headers provide two ways to pass existing string storage through the C ABI: a UTF-8 helper in `utf8_string.hpp`, and the encoding-aware `BorrowedNativeString` and `NativeString` types.

## Headers and CMake

For the UTF-8 helper:

```cpp
#include <emex/interop/strings/utf8_string.hpp>
```

For the encoding-aware types:

```cpp
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/native_string.hpp>
```

When using this repository as a CMake subdirectory, link `OverEngineered::Emex::Cpp::Strings` to your target. It supplies the C++23 requirement and both include directories:

```cmake
add_subdirectory(path/to/OverEngineered.Emex.Interop)
target_link_libraries(my_target PRIVATE OverEngineered::Emex::Cpp::Strings)
```

## Borrow a UTF-8 string

`BorrowUtf8String` accepts `std::string_view` and `std::u8string_view` and returns an `emex_utf8_string`:

```cpp
#include <string>
#include <emex/interop/strings/utf8_string.hpp>

const std::string name = "Ada";
const emex_utf8_string value = emex::interop::BorrowUtf8String(name);
```

The returned value points into `name`; it does not copy or own the characters. Keep the source alive and do not invalidate its storage while the view is in use. Passing a temporary `std::string` is rejected at compile time. Convert text from a legacy code page to UTF-8 before using this helper.

## Encoding-aware strings

`BorrowedNativeString` accepts `char`, `char8_t`, `char16_t`, `char32_t`, and `wchar_t` strings and string views. It records the encoding in `emex_string` metadata and uses byte lengths. `wchar_t` is treated as UTF-16 when it is 2 bytes and UTF-32 when it is 4 bytes.

```cpp
#include <string>
#include <emex/interop/strings/borrowed_native_string.hpp>

const std::u16string name = u"Ada";
const emex::interop::BorrowedNativeString borrowed{name};
const emex_string value = borrowed.View();
```

As with the UTF-8 helper, the source must outlive every use of the view. Constructing from a null pointer produces an absent string; an empty string or string view produces a present empty value.

`NativeString` can be constructed from a `BorrowedNativeString` and exposes the ABI value through `View()`. It is also copyable and movable. Do not treat either C++ wrapper as an ABI struct: pass the result of `View()` across the boundary.
