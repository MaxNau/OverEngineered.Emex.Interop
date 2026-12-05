#pragma once

#include <emex/interop/string.h>

#include <string>
#include <string_view>

namespace emex::interop
{
    // Borrows text. The result is valid only while the source
    // is alive and unchanged.
    [[nodiscard]] inline emex_utf8_string BorrowUtf8String(
        std::string_view value) noexcept
    {
        return { value.data(), value.size() };
    }

    [[nodiscard]] inline emex_utf8_string BorrowUtf8String(
        std::u8string_view value) noexcept
    {
        return { reinterpret_cast<const char*>(value.data()), value.size() };
    }

    // Rejects temporary strings at compile time.
    // const&& so that const temporaries are rejected too.
    template<typename Char, typename Traits, typename Allocator>
    emex_utf8_string BorrowUtf8String(
        const std::basic_string<Char, Traits, Allocator>&&) = delete;
}
