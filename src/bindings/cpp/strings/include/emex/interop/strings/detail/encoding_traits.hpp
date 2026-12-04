#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/string_metadata.hpp>

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace emex::interop::detail
{
    // char is treated as UTF-8. Text in a legacy code page
    // (e.g. from Win32 "A" APIs) must be converted first.
    // wchar_t is UTF-16 where it is 2 bytes (Windows)
    // and UTF-32 where it is 4 bytes.
    template<typename Char>
    concept SupportedStringUnit =
        std::is_same_v<Char, char> ||
        std::is_same_v<Char, char8_t> ||
        std::is_same_v<Char, char16_t> ||
        std::is_same_v<Char, char32_t> ||
        std::is_same_v<Char, wchar_t>;

    template<SupportedStringUnit Char>
    inline constexpr StringEncoding StringEncodingFor =
        sizeof(Char) == 1 ? StringEncoding::Utf8 :
        sizeof(Char) == 2 ? StringEncoding::Utf16 :
        StringEncoding::Utf32;

    // Builds a borrowed view over data. Never produces an absent string:
    // (nullptr, 0) yields an empty one, matching a default-constructed
    // string_view.
    //
    // Preconditions:
    // - data != nullptr || size == 0;
    // - size * sizeof(Char) does not overflow;
    // - if nullTerminated, data[size] is a zero code unit.
    template<SupportedStringUnit Char>
    [[nodiscard]] inline emex_string MakeStringView(
        const Char* data,
        std::size_t size,
        bool nullTerminated = false) noexcept
    {
        static_assert(
            sizeof(Char) == CodeUnitSize(StringEncodingFor<Char>) &&
            alignof(Char) == sizeof(Char),
            "Code unit type must match its encoding's size and alignment.");

        assert(data != nullptr || size == 0);
        assert(size <= std::numeric_limits<std::size_t>::max() / sizeof(Char));

        if (data == nullptr)
        {
            static constexpr Char empty{};

            data = &empty;
            size = 0;
            nullTerminated = true;
        }

        emex_string view{};
        view.data = data;
        view.length = size * sizeof(Char);
        view.metadata = StringMetadata{}
            .WithEncoding(StringEncodingFor<Char>)
            .WithOwnership(StringOwnership::Borrowed)
            .WithNullTerminated(nullTerminated)
            .Value();

        return view;
    }

    // Checks an emex_string received across the ABI against the rules
    // in string.h. Does not read the string data.
    [[nodiscard]] inline bool IsValidString(const emex_string& value) noexcept
    {
        const StringMetadata metadata{ value.metadata };

        if (!metadata.IsValid())
        {
            return false;
        }

        if (value.data == nullptr)
        {
            return value.length == 0 && !metadata.IsNullTerminated();
        }

        const std::size_t unit = CodeUnitSize(metadata.Encoding());

        return value.length % unit == 0 &&
            reinterpret_cast<std::uintptr_t>(value.data) % unit == 0;
    }
}
