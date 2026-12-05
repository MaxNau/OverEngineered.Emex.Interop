# <img src="https://raw.githubusercontent.com/MaxNau/OverEngineered.Emex.Interop/main/assets/logo/emex_logo.png" width="32" height="32" alt=""> OverEngineered.Emex.Interop

C, C++, and .NET types for passing strings across a native ABI. The library provides borrowed string views; it does not provide a general P/Invoke layer or an ownership-transfer protocol.

## Packages and headers

The native package provides C and C++ headers. The managed NuGet package provides the .NET assembly. They can be used independently.

The ABI is defined in:

- `include/emex/interop/string.h` — `emex_utf8_string`, `emex_string`, and `emex_string32`.
- `include/emex/interop/string_metadata.h` — encoding and ownership values and the `emex_string` metadata layout.
- `src/bindings/cpp/strings/include/emex/interop/strings/utf8_string.hpp` — C++ helpers for borrowing UTF-8 strings.
- `src/bindings/cpp/strings/include/emex/interop/strings/` — C++ `BorrowedNativeString` and `NativeString` helpers.

The C metadata header is the source of truth for the managed encoding values and metadata field positions. A source generator reads it while building the library. The generated definitions are compiled into the .NET assembly; NuGet consumers do not need the header or generator. Native headers are distributed separately in the native package.

## String representation

`emex_utf8_string` is a pointer and byte length for UTF-8 data. `emex_string` adds a 64-bit metadata field describing encoding, ownership, and null termination. Length is always measured in bytes; embedded NULs are included when they fall within the specified length.

For both string types:

- **Absent:** `data == NULL` and `length == 0`.
- **Present but empty:** `data != NULL` and `length == 0`.

These structs are views, not owners. The producer must keep the pointed-to storage alive and unchanged for as long as the consumer can read it. `Owned` and `Shared` metadata values are reserved; producers currently use `Borrowed`.

## Native use

C can initialize the ABI struct directly:

```c
#include <emex/interop/string.h>

static const char name[] = "Ada";
static const emex_utf8_string value = {
    .data = name,
    .length = sizeof(name) - 1
};
```

C++ can create a borrowed UTF-8 view:

```cpp
#include <string>
#include <emex/interop/strings/utf8_string.hpp>

const std::string name = "Ada";
const emex_utf8_string value = emex::interop::BorrowUtf8String(name);
```

The view is valid only while `name` remains alive and its storage is not invalidated. The helper rejects temporary owning strings, but the caller remains responsible for the source lifetime.

When adding the repository as a CMake subdirectory, link the C ABI target:

```cmake
add_subdirectory(path/to/OverEngineered.Emex.Interop)
target_link_libraries(my_target PRIVATE OverEngineered::Emex::Interop)
```

The C++ string helpers are exposed through `OverEngineered::Emex::Cpp::Strings`.

## .NET use

Install the NuGet package:

```sh
dotnet add package OverEngineered.Emex.Interop
```

`NativeUtf8String` represents the pointer-and-length UTF-8 type. `NativeString` represents the encoding-aware string and its metadata. Both provide `AsSpan()` for reading bytes without copying and `GetString()` for decoding into managed storage. The native memory must remain valid while a span is being read. `GetString()` returns `null` for an absent value; `ToString()` treats absence as an empty string.

## Build and test

Requirements: CMake 4.3.1+, C11 and C++23 compilers, and the .NET 10 SDK. The first native test build fetches Unity and GoogleTest.

From the repository root, configure and run the native tests:

```sh
cmake --preset default
cmake --build --preset run-native-tests
```

To build the native package, package smoke tests, native tests, and the managed interop fixture together:

```sh
cmake --build --preset build_package_and_test
```

Run the managed unit tests with:

```sh
dotnet test tests/managed/OverEngineered.Emex.Interop.Tests/OverEngineered.Emex.Interop.Tests.csproj --configuration Release
```

The E2E tests use the fixture produced by `build_package_and_test`:

```sh
dotnet test tests/interop/managed/OverEngineered.Emex.Interop.E2E.Tests.csproj --configuration Release
```

The E2E suite checks the C ABI across native C++, the exported C interface, and C#, including encoding, byte lengths, metadata, absent and empty values, and embedded NULs.

## Release

The managed package can be built locally with:

```sh
dotnet pack src/managed/OverEngineered.Emex.Interop/OverEngineered.Emex.Interop.csproj --configuration Release --output artifacts/nuget
```

Release workflows run from version tags based on `VERSION` (currently `0.2.0`): `v0.2.0` publishes both packages, `native-v0.2.0` publishes the native package, and `managed-v0.2.0` publishes the NuGet package. The managed release uses NuGet Trusted Publishing; its workflow also requires the `NUGET_USER` repository secret.
