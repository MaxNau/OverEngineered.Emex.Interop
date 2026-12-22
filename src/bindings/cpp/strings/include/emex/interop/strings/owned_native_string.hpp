#pragma once

#include <emex/interop/strings/string.hpp>
#include <emex/interop/strings/detail/string_state.hpp>

#include <string>
#include <string_view>
#include <utility>

namespace emex::interop
{
    class NativeString;

    class OwnedNativeString
    {
    public:
        OwnedNativeString() noexcept = default;

        // Takes the string. A storage model that can adopt a string does
        // so without copying its characters; the others copy them once.
        template<
            detail::SupportedStringUnit Char,
            typename Traits,
            typename Allocator>
        explicit OwnedNativeString(
            std::basic_string<Char, Traits, Allocator>&& value)
            : state_(detail::StringState::Own(std::move(value)))
        {
        }

        // Copies the characters once, straight into the storage. There is
        // no temporary string.
        template<
            detail::SupportedStringUnit Char,
            typename Traits,
            typename Allocator>
        explicit OwnedNativeString(
            const std::basic_string<Char, Traits, Allocator>& value)
            : state_(detail::StringState::Own<Char>(
                value.data(),
                value.size()))
        {
        }

        // Copies the characters once, straight into the storage.
        template<
            detail::SupportedStringUnit Char,
            typename Traits>
        explicit OwnedNativeString(
            std::basic_string_view<Char, Traits> value)
            : state_(detail::StringState::Own<Char>(
                value.data(),
                value.size()))
        {
        }

        ~OwnedNativeString() = default;

        OwnedNativeString(const OwnedNativeString&) = delete;
        OwnedNativeString& operator=(const OwnedNativeString&) = delete;

        OwnedNativeString(OwnedNativeString&& other) noexcept
            : state_(std::move(other.state_))
        {
        }

        OwnedNativeString& operator=(OwnedNativeString&& other) noexcept
        {
            state_ = std::move(other.state_);

            return *this;
        }

        [[nodiscard]] emex_string View() const noexcept
        {
            return state_.View();
        }

        [[nodiscard]] bool Empty() const noexcept
        {
            return View().length == 0;
        }

        [[nodiscard]] bool IsAbsent() const noexcept
        {
            return interop::IsAbsent(View());
        }

    private:
        detail::StringState state_;

        friend class NativeString;
    };
}
