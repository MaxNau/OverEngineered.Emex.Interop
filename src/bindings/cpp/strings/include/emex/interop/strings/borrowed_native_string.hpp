#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/string.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>

#include <string>
#include <string_view>
#include <type_traits>

namespace emex::interop
{
    // Non-owning view. The source must outlive every use of the view.
    //
    // Absent only when default-constructed or built from a null pointer.
    // A default-constructed string_view gives an empty string.
    class BorrowedNativeString
    {
    public:
        BorrowedNativeString() noexcept = default;

        // Null-terminated string. nullptr yields an absent string.
        template<detail::SupportedStringUnit Char>
        BorrowedNativeString(const Char* value) noexcept
            : value_(interop::BorrowString(value))
        {
        }

        template<
            detail::SupportedStringUnit Char,
            typename Traits>
        BorrowedNativeString(
            std::basic_string_view<Char, Traits> value) noexcept
            : value_(interop::BorrowString(value))
        {
        }

        template<
            detail::SupportedStringUnit Char,
            typename Traits,
            typename Allocator>
        BorrowedNativeString(
            const std::basic_string<Char, Traits, Allocator>& value) noexcept
            : value_(interop::BorrowString(value))
        {
        }

        // const&& so that const temporaries are rejected too.
        template<typename Char, typename Traits, typename Allocator>
        BorrowedNativeString(
            const std::basic_string<Char, Traits, Allocator>&&) = delete;

        [[nodiscard]] emex_string View() const noexcept
        {
            return value_;
        }

    private:
        emex_string value_{};
    };

    static_assert(sizeof(BorrowedNativeString) == sizeof(emex_string));
    static_assert(std::is_nothrow_copy_constructible_v<BorrowedNativeString>);
    static_assert(std::is_trivially_copyable_v<BorrowedNativeString>);
}
