#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

#include <cassert>
#include <type_traits>
#include <utility>

namespace emex::interop
{
    // Holds either a borrowed view or a reference to shared storage.
    // While it holds storage, state_ is a private token, not a string:
    // only View() may cross the ABI.
    class NativeString
    {
    public:
        NativeString() noexcept = default;

        NativeString(const BorrowedNativeString& value) noexcept
            : state_(value.View())
        {
            assert(detail::IsValidString(state_));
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

            assert(detail::IsValidString(next));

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

        // True for both empty and absent strings.
        [[nodiscard]] bool Empty() const noexcept
        {
            return View().length == 0;
        }

        [[nodiscard]] bool IsAbsent() const noexcept
        {
            const emex_string value = View();

            return value.data == nullptr && value.length == 0;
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

    // Same size as emex_string, but never copy or cast one into the other.
    static_assert(sizeof(NativeString) == sizeof(emex_string));
    static_assert(std::is_nothrow_copy_constructible_v<NativeString>);
    static_assert(std::is_nothrow_move_constructible_v<NativeString>);
}
