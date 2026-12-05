#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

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
    // A borrowed string, or a reference to shared storage (owned and
    // shared strings). The C++ counterpart of the managed NativeString;
    // its members are the string.hpp functions applied to View().
    //
    // While it holds storage, state_ is a private token, not a string:
    // only View() may cross the ABI. Never copy or cast a NativeString
    // into an emex_string.
    class NativeString
    {
    public:
        NativeString() noexcept = default;

        NativeString(const BorrowedNativeString& value) noexcept
            : state_(value.View())
        {
            assert(interop::IsValid(state_));
        }

        ~NativeString()
        {
            Release(state_);
        }

        NativeString(const NativeString& other) noexcept
            : state_(other.state_)
        {
            Retain(state_);
        }

        NativeString& operator=(const NativeString& other) noexcept
        {
            if (this != &other)
            {
                Retain(other.state_);
                Release(state_);
                state_ = other.state_;
            }

            return *this;
        }

        NativeString(NativeString&& other) noexcept
            : state_(std::exchange(other.state_, emex_string{}))
        {
        }

        NativeString& operator=(NativeString&& other) noexcept
        {
            if (this != &other)
            {
                Release(state_);
                state_ = std::exchange(other.state_, emex_string{});
            }

            return *this;
        }

        // value must not view storage this NativeString holds:
        // that storage may be freed before the view is stored.
        NativeString& operator=(const BorrowedNativeString& value) noexcept
        {
            const emex_string next = value.View();

            assert(interop::IsValid(next));

            Release(state_);
            state_ = next;

            return *this;
        }

        [[nodiscard]] emex_string View() const noexcept
        {
            if (detail::IsStorageToken(state_))
            {
                return detail::GetStorage(state_)->View();
            }

            return state_;
        }

        [[nodiscard]] bool OwnsStorage() const noexcept
        {
            return detail::IsStorageToken(state_);
        }

        [[nodiscard]] bool IsAbsent() const noexcept
        {
            return interop::IsAbsent(View());
        }

        // True for both empty and absent strings.
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return interop::IsEmpty(View());
        }

        // Length in bytes, excluding any terminator.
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

        // Requires IsValid().
        [[nodiscard]] std::span<const std::byte> AsSpan() const noexcept
        {
            return interop::AsSpan(View());
        }

        // Requires IsValid<Char>(). Valid while this NativeString is
        // alive and unchanged.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::basic_string_view<Char> AsChars() const noexcept
        {
            return interop::AsChars<Char>(View());
        }

        // Requires IsValid<Char>(). nullopt when the string is absent.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::optional<std::basic_string<Char>> GetString() const
        {
            return interop::GetString<Char>(View());
        }

        // Treats absent, invalid and unsupported strings as empty.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] std::basic_string<Char> ToString() const
        {
            return interop::ToString<Char>(View());
        }

    private:
        static void Retain(const emex_string& state) noexcept
        {
            if (detail::IsStorageToken(state))
            {
                detail::AddReference(detail::GetStorage(state));
            }
        }

        static void Release(const emex_string& state) noexcept
        {
            if (detail::IsStorageToken(state))
            {
                detail::ReleaseReference(detail::GetStorage(state));
            }
        }

        emex_string state_{};
    };

    static_assert(sizeof(NativeString) == sizeof(emex_string));
    static_assert(std::is_nothrow_copy_constructible_v<NativeString>);
    static_assert(std::is_nothrow_move_constructible_v<NativeString>);
}
