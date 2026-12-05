#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>

#include <cassert>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// C++ helpers for emex_string, with the same members and conventions
// as the managed NativeString:
// - IsAbsent is true for an absent string (data == NULL && length == 0),
//   and GetString returns nullopt for it, where .NET returns null;
// - IsEmpty is true for both empty and absent strings;
// - ToString treats absent, invalid and unsupported strings as empty.
// All inline and allocation-free, except GetString and ToString.
namespace emex::interop
{
    // ============================================================
    // Borrowing
    // ============================================================

    // Borrows a null-terminated string. The result is valid only while
    // the source is alive and unchanged. nullptr yields an absent string.
    template<detail::SupportedStringUnit Char>
    [[nodiscard]] emex_string BorrowString(const Char* value) noexcept
    {
        return value != nullptr
            ? detail::MakeStringView<Char>(
                value,
                std::char_traits<Char>::length(value),
                true)
            : emex_string{};
    }

    // Borrows text. The result is valid only while the source is alive
    // and unchanged. A default-constructed string_view yields an empty
    // string.
    template<
        detail::SupportedStringUnit Char,
        typename Traits>
    [[nodiscard]] emex_string BorrowString(
        std::basic_string_view<Char, Traits> value) noexcept
    {
        return detail::MakeStringView<Char>(value.data(), value.size());
    }

    // Borrows text. The result is valid only while the source is alive
    // and unchanged.
    template<
        detail::SupportedStringUnit Char,
        typename Traits,
        typename Allocator>
    [[nodiscard]] emex_string BorrowString(
        const std::basic_string<Char, Traits, Allocator>& value) noexcept
    {
        return detail::MakeStringView<Char>(value.data(), value.size(), true);
    }

    // Rejects temporary strings at compile time.
    // const&& so that const temporaries are rejected too.
    template<typename Char, typename Traits, typename Allocator>
    emex_string BorrowString(
        const std::basic_string<Char, Traits, Allocator>&&) = delete;

    // ============================================================
    // Reading
    // ============================================================

    [[nodiscard]] inline bool IsAbsent(const emex_string& value) noexcept
    {
        return value.data == nullptr && value.length == 0;
    }

    // True for both empty and absent strings.
    [[nodiscard]] inline bool IsEmpty(const emex_string& value) noexcept
    {
        return value.length == 0;
    }

    // Length in bytes, excluding any terminator.
    [[nodiscard]] inline std::size_t Length(const emex_string& value) noexcept
    {
        return value.length;
    }

    [[nodiscard]] inline StringMetadata Metadata(const emex_string& value) noexcept
    {
        return StringMetadata{ value.metadata };
    }

    // Meaningful only when IsValid(value) is true.
    [[nodiscard]] inline StringEncoding Encoding(const emex_string& value) noexcept
    {
        return Metadata(value).Encoding();
    }

    // Meaningful only when IsValid(value) is true.
    [[nodiscard]] inline StringOwnership Ownership(const emex_string& value) noexcept
    {
        return Metadata(value).Ownership();
    }

    [[nodiscard]] inline bool IsNullTerminated(const emex_string& value) noexcept
    {
        return Metadata(value).IsNullTerminated();
    }

    // True when the value follows the rules in string.h and is borrowed.
    // Owned and shared strings have no release path yet.
    [[nodiscard]] inline bool IsValid(const emex_string& value) noexcept
    {
        return detail::IsValidString(value) &&
            Ownership(value) == StringOwnership::Borrowed;
    }

    // IsValid(value), and the encoding matches Char.
    template<detail::SupportedStringUnit Char>
    [[nodiscard]] bool IsValid(const emex_string& value) noexcept
    {
        return IsValid(value) &&
            Encoding(value) == detail::StringEncodingFor<Char>;
    }

    // The bytes, without copying. Requires IsValid(value).
    [[nodiscard]] inline std::span<const std::byte> AsSpan(const emex_string& value) noexcept
    {
        assert(IsValid(value));

        return { static_cast<const std::byte*>(value.data), value.length };
    }

    // The code units, without copying. Requires IsValid<Char>(value).
    // data() is a C string when IsNullTerminated(value) is true.
    template<detail::SupportedStringUnit Char>
    [[nodiscard]] std::basic_string_view<Char> AsChars(const emex_string& value) noexcept
    {
        assert(IsValid<Char>(value));

        return {
            static_cast<const Char*>(value.data),
            value.length / sizeof(Char)
        };
    }

    // A copy of the code units, or nullopt when the string is absent.
    // Requires IsValid<Char>(value).
    template<detail::SupportedStringUnit Char>
    [[nodiscard]] std::optional<std::basic_string<Char>> GetString(const emex_string& value)
    {
        assert(IsValid<Char>(value));

        if (IsAbsent(value))
        {
            return std::nullopt;
        }

        return std::basic_string<Char>{ AsChars<Char>(value) };
    }

    // A copy of the code units, treating an absent, invalid or
    // unsupported string as empty.
    template<detail::SupportedStringUnit Char>
    [[nodiscard]] std::basic_string<Char> ToString(const emex_string& value)
    {
        if (!IsValid<Char>(value))
        {
            return {};
        }

        return std::basic_string<Char>{ AsChars<Char>(value) };
    }
}
