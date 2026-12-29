#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/owned_native_string.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>
#include <emex/interop/strings/detail/string_state.hpp>

#include <cassert>
#include <cstddef>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace emex::interop
{
    class NativeString
    {
    public:
        NativeString() noexcept = default;

        NativeString(const BorrowedNativeString& value) noexcept
            : state_(value.View())
        {
            assert(interop::IsValid(value.View()));
        }

        // Adopts the owned string.
        NativeString(OwnedNativeString&& value) noexcept
            : state_(std::move(value.state_))
        {
        }

        NativeString& operator=(const BorrowedNativeString& value) noexcept
        {
            const emex_string next = value.View();

            assert(interop::IsValid(next));

            state_.Borrow(next);

            return *this;
        }

        // Adopts the owned string.
        NativeString& operator=(OwnedNativeString&& value) noexcept
        {
            state_ = std::move(value.state_);

            return *this;
        }

        // Wraps a string received over the ABI, whatever its encoding. The string
        // must be borrowed and must outlive every use of the result.
        [[nodiscard]] static NativeString Borrow(const emex_string& value) noexcept
        {
            assert(interop::IsValid(value));

            return NativeString{ value };
        }

        // A string that holds its own characters, in the same encoding.
        //
        // An owned string is returned as it is: inline characters are copied
        // as bits and shared storage is retained, so nothing is allocated.
        // A borrowed string is copied once into owned storage, so the result
        // does not depend on the source. An absent string stays absent.
        // May throw std::bad_alloc, only for a borrowed string that does not
        // fit inline.
        [[nodiscard]] NativeString Copy() const
        {
            if (state_.HoldsStorage())
            {
                return *this;
            }

            const emex_string view = state_.View();

            if (interop::IsAbsent(view))
            {
                return NativeString{};
            }

            switch (interop::Encoding(view))
            {
            case StringEncoding::Utf8:
                return NativeString{ detail::StringState::Own<char>(
                    static_cast<const char*>(view.data),
                    view.length / sizeof(char)) };

            case StringEncoding::Utf16:
                return NativeString{ detail::StringState::Own<char16_t>(
                    static_cast<const char16_t*>(view.data),
                    view.length / sizeof(char16_t)) };

            case StringEncoding::Utf32:
                return NativeString{ detail::StringState::Own<char32_t>(
                    static_cast<const char32_t*>(view.data),
                    view.length / sizeof(char32_t)) };
            }

            assert(false && "The string has an undefined encoding.");

            return NativeString{};
        }

        [[nodiscard]] emex_string View() const noexcept
        {
            return state_.View();
        }

        [[nodiscard]] bool OwnsStorage() const noexcept
        {
            return state_.HoldsStorage();
        }

        [[nodiscard]] bool IsAbsent() const noexcept
        {
            return interop::IsAbsent(View());
        }

        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return interop::IsEmpty(View());
        }

        [[nodiscard]] std::size_t Length() const noexcept
        {
            return interop::Length(View());
        }

        [[nodiscard]] StringMetadata Metadata() const noexcept
        {
            return interop::Metadata(View());
        }

        [[nodiscard]] StringEncoding Encoding() const noexcept
        {
            return interop::Encoding(View());
        }

        [[nodiscard]] StringOwnership Ownership() const noexcept
        {
            return interop::Ownership(View());
        }

        [[nodiscard]] bool IsNullTerminated() const noexcept
        {
            return interop::IsNullTerminated(View());
        }

        [[nodiscard]] bool IsValid() const noexcept
        {
            return interop::IsValid(View());
        }

        template<detail::SupportedStringUnit Char>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return interop::IsValid<Char>(View());
        }

        [[nodiscard]] std::span<const std::byte> AsSpan() const noexcept
        {
            return interop::AsSpan(View());
        }

        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::basic_string_view<Char> AsChars() const noexcept
        {
            return interop::AsChars<Char>(View());
        }

        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::optional<std::basic_string<Char>> GetString() const
        {
            return interop::GetString<Char>(View());
        }

        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::basic_string<Char> ToString() const
        {
            return interop::ToString<Char>(View());
        }

    private:
        explicit NativeString(const emex_string& value) noexcept
            : state_(value)
        {
        }

        explicit NativeString(detail::StringState&& state) noexcept
            : state_(std::move(state))
        {
        }

        detail::StringState state_;
    };

    static_assert(sizeof(NativeString) == sizeof(emex_string));
    static_assert(std::is_nothrow_copy_constructible_v<NativeString>);
    static_assert(std::is_nothrow_move_constructible_v<NativeString>);
}
