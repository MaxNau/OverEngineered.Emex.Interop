#pragma once

#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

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
        }

        ~NativeString()
        {
            Reset();
        }

        NativeString(const NativeString& other) noexcept
            : state_(other.state_)
        {
            AddReferenceIfOwned();
        }

        NativeString& operator=(const NativeString& other) noexcept
        {
            if (this != &other)
            {
                if (detail::IsStorageToken(other.state_))
                {
                    detail::AddReference(
                        detail::GetStorage(other.state_));
                }

                Reset();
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
                Reset();
                state_ = std::exchange(other.state_, emex_string{});
            }

            return *this;
        }

        NativeString& operator=(
            const BorrowedNativeString& value) noexcept
        {
            Reset();
            state_ = value.View();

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
        void AddReferenceIfOwned() noexcept
        {
            if (detail::IsStorageToken(state_))
            {
                detail::AddReference(
                    detail::GetStorage(state_));
            }
        }

        void Reset() noexcept
        {
            if (detail::IsStorageToken(state_))
            {
                detail::ReleaseReference(
                    detail::GetStorage(state_));
            }

            state_ = {};
        }

        emex_string state_{};
    };

    static_assert(sizeof(BorrowedNativeString) == sizeof(emex_string));
}
