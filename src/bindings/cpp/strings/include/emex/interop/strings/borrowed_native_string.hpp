#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>

#include <string>
#include <string_view>

namespace emex::interop
{
    class BorrowedNativeString
    {
    public:
        BorrowedNativeString() noexcept = default;

        template<
            detail::SupportedStringUnit Char,
            typename Traits>
        BorrowedNativeString(
            std::basic_string_view<Char, Traits> value) noexcept
            : value_(detail::MakeStringView<Char>(
                value.data(),
                value.size()))
        {
        }

        template<
            detail::SupportedStringUnit Char,
            typename Traits,
            typename Allocator>
        BorrowedNativeString(
            const std::basic_string<Char, Traits, Allocator>& value) noexcept
            : BorrowedNativeString(
                std::basic_string_view<Char, Traits>{
                    value.data(),
                    value.size()
                })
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
}
