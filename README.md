<h1><img src="assets/logo/emex_logo.svg" width="40" height="32" alt=""> OverEngineered.Emex.Interop</h1>

A small C/C++ and .NET interop library for representing UTF-8 strings across a native ABI.

The native API is a C-compatible pointer-and-byte-length struct. The C++ helper creates a **borrowed view** over existing string storage; it does not allocate or take ownership. The .NET type mirrors that ABI and lets consumers inspect the bytes or decode them to a managed string.

## What's included

- `include/emex/interop/string.h` — C-compatible `emex_utf8_string` ABI type.
- `include/emex/interop/string.hpp` — C++ `BorrowUtf8String` helpers for `std::string_view` and `std::u8string_view`.
- `include/emex/interop/version.h` — native version macros.
- `src/managed/OverEngineered.Emex.Interop/NativeUtf8String.cs` — .NET representation of the ABI view.

This library defines the string representation, not a complete P/Invoke binding or an ownership-transfer protocol. Applications define their own exported functions and managed bindings for the surrounding native types and functions.

## ABI and lifetime contract

`emex_utf8_string` contains a `const char* data` and a `size_t length`. The length is measured in **bytes**, and the data is not required to be null-terminated. Embedded NUL bytes are therefore part of the string when included in `length`.

- **Absent:** `data == NULL` and `length == 0`.
- **Present but empty:** `data != NULL` and `length == 0`.
- **Non-empty:** `data` points to at least `length` readable bytes containing UTF-8.

The struct does not own its memory. Keep the underlying storage alive and unchanged for the entire time a consumer may read the view. Do not free the pointer from the receiving side. `BorrowUtf8String` rejects temporary `std::string`/`std::u8string` values at compile time, but the caller is still responsible for maintaining the source's lifetime and avoiding invalidation or mutation.

## Native usage

C consumers can use the ABI type directly:

```c
#include <emex/interop/string.h>

static const char name[] = "Ada";
static const emex_utf8_string person_name = {
    .data = name,
    .length = sizeof(name) - 1
};
```

C++ consumers can create a borrowed ABI view from existing storage:

```cpp
#include <string>
#include <emex/interop/string.hpp>

const std::string name = "Ada";
const emex_utf8_string person_name = emex::interop::BorrowUtf8String(name);
```

`person_name` remains valid only while `name` remains alive and its storage is not invalidated. For longer-lived native objects, keep the string as a member of the owning object and expose the view only while that object is alive.

The project exports the header-only CMake target `OverEngineered::Emex::Interop`:

```cmake
add_subdirectory(path/to/OverEngineered.Emex.Interop)
target_link_libraries(my_target PRIVATE OverEngineered::Emex::Interop)
```

## .NET usage

Install the managed library from NuGet:

```sh
dotnet add package OverEngineered.Emex.Interop
```

`NativeUtf8String` mirrors the pointer-and-length layout and provides `Length`, `AsSpan()`, and `GetString()`. `GetString()` copies and decodes the bytes; `AsSpan()` reads the native memory without copying. Both require the native storage to remain valid for the duration of the read. The default value represents an absent string, and invalid UTF-8 is decoded using .NET's replacement-character behavior.

The type is an ABI value, not an owner. A native binding may marshal an `emex_utf8_string` field into `NativeUtf8String`, but must not retain or read it after the native owner invalidates the memory.

## Build and test

Requirements:

- CMake 4.3.1 or newer.
- A C11 and C++23 compiler supported by CMake.
- .NET 10 SDK for managed tests.
- Network access on the first native-test build to fetch GoogleTest.

### Native tests

From the repository root:

```sh
cmake --preset default
cmake --build --preset run-native-tests
```

The native test suite includes C and C++ checks for ABI layout, byte lengths, embedded NULs, empty/absent values, and the C++ borrowing helpers.

### Managed unit tests

```sh
dotnet restore OverEngineered.Emex.Interop.slnx
dotnet test tests/managed/OverEngineered.Emex.Interop.Tests/OverEngineered.Emex.Interop.Tests.csproj --configuration Release
```

### Package the managed library

Create a NuGet package from the repository root:

```sh
dotnet pack src/managed/OverEngineered.Emex.Interop/OverEngineered.Emex.Interop.csproj --configuration Release --output artifacts/nuget
```

The package contains the managed assembly and this README. Create a version tag to select release workflows: `v0.1.0` runs both native and managed releases, `native-v0.1.0` runs only the native release, and `managed-v0.1.0` runs only the NuGet release. Each publishes version `0.1.0`. NuGet publishing uses Trusted Publishing; configure the NuGet policy for `.github/workflows/managed-release.yml` and add the repository Actions secret `NUGET_USER` with your NuGet.org username.

### C/C++/C# end-to-end tests

The E2E test project loads a native fixture that exposes C ABI contracts for managed consumption. Build that fixture first, then run the managed E2E project:

```sh
cmake -S tests/interop -B artifacts/interop-test-fixtures -DCMAKE_BUILD_TYPE=Release
cmake --build artifacts/interop-test-fixtures --config Release
dotnet test tests/interop/managed/OverEngineered.Emex.Interop.E2E.Tests.csproj --configuration Release
```

The E2E cases exercise the ABI from C++ through the exported C interface into C#, including UTF-8 byte lengths, embedded NULs, absent versus empty strings, Unicode edge cases, malformed UTF-8 decoding, and C++-owned storage exposed as a borrowed view.
