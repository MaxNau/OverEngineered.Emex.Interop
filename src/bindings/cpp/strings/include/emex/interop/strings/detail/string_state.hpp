#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/config.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/storage/std_string_storage.hpp>
#include <emex/interop/strings/detail/storage/single_block_storage.hpp>
#include <emex/interop/strings/detail/storage/sso_storage.hpp>

#include <cassert>
#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

namespace emex::interop::detail
{
    // The representation behind NativeString, OwnedNativeString and
    // SharedNativeString: a borrowed emex_string, or an owned string
    // whose state belongs to the storage model DefaultStringStorage
    // (config.hpp).
    //
    // A storage model is a type with these static members:
    //
    //   template<SupportedStringUnit Char>
    //   static emex_string Create(const Char* data, std::size_t size);
    //       The state for an owned copy of the characters.
    //       May throw std::bad_alloc.
    //
    //   Optionally a Create(std::basic_string<...> value) overload that
    //   adopts the string without copying its characters.
    //
    //   static emex_string View(const emex_string& state) noexcept;
    //       The clean emex_string for a state, borrowed or owned. The
    //       state must be the owning object's own member, because an
    //       inline view points into it.
    //
    //   static bool IsOwned(const emex_string& state) noexcept;
    //       The state holds its characters, inline or in shared storage.
    //
    //   static bool IsShared(const emex_string& state) noexcept;
    //       Copying or destroying the state needs Retain and Release.
    //
    //   static void Retain(const emex_string& state) noexcept;
    //   static void Release(const emex_string& state) noexcept;
    //
    // An owned state is private, not a string: only View() may cross the
    // ABI. Never copy or cast a StringState into an emex_string.
    //
    // Copy, move and destruction manage references through the model, so
    // a type that holds a StringState needs no special members of its own.
    class StringState
    {
    public:
        StringState() noexcept = default;

        // Borrowed view. The source must outlive the state.
        explicit StringState(const emex_string& borrowed) noexcept
            : state_(borrowed)
        {
            assert(!Storage::IsOwned(borrowed));
        }

        // An owned copy of the characters. May throw std::bad_alloc.
        template<SupportedStringUnit Char>
        [[nodiscard]] static StringState Own(
            const Char* data,
            std::size_t size)
        {
            return StringState(
                AdoptTag{},
                Storage::Create<Char>(data, size));
        }

        // Takes value, which is taken by reference so it is not moved an
        // extra time. A model that can adopt a string does so without
        // copying its characters; the others copy them.
        template<SupportedStringUnit Char, typename Traits, typename Allocator>
        [[nodiscard]] static StringState Own(
            std::basic_string<Char, Traits, Allocator>&& value)
        {
            if constexpr (requires { Storage::Create(std::move(value)); })
            {
                return StringState(
                    AdoptTag{},
                    Storage::Create(std::move(value)));
            }
            else
            {
                return Own<Char>(value.data(), value.size());
            }
        }

        ~StringState()
        {
            Release(state_);
        }

        StringState(const StringState& other) noexcept
            : state_(other.state_)
        {
            Retain(state_);
        }

        StringState& operator=(const StringState& other) noexcept
        {
            if (this != &other)
            {
                Retain(other.state_);
                Release(state_);
                state_ = other.state_;
            }

            return *this;
        }

        StringState(StringState&& other) noexcept
            : state_(std::exchange(other.state_, emex_string{}))
        {
        }

        StringState& operator=(StringState&& other) noexcept
        {
            if (this != &other)
            {
                if (state_.data != nullptr)
                {
                    Release(state_);
                }

                state_.data = other.state_.data;
                state_.length = other.state_.length;
                state_.metadata = other.state_.metadata;

                other.state_.data = nullptr;
                other.state_.length = 0;
                other.state_.metadata = 0;
            }

            return *this;
        }

        // Replaces the state with a borrowed view. value must not view
        // characters this state holds, in shared storage or inline: they
        // may be gone before the view is stored.
        void Borrow(emex_string value) noexcept
        {
            assert(!Storage::IsOwned(value));

            Release(state_);
            state_ = value;
        }

        // The string this state represents. For an owned string the view
        // is valid while this object holds it, and for an inline string
        // only while this object is alive and unmoved.
        [[nodiscard]] emex_string View() const noexcept
        {
            return Storage::View(state_);
        }

        // True when the state holds its characters, inline or in shared
        // storage. False for a borrowed or absent string.
        [[nodiscard]] bool HoldsStorage() const noexcept
        {
            return Storage::IsOwned(state_);
        }

    private:
        using Storage = DefaultStringStorage;

        struct AdoptTag
        {
        };

        StringState(AdoptTag, const emex_string& owned) noexcept
            : state_(owned)
        {
            assert(Storage::IsOwned(owned));
        }

        static void Retain(const emex_string& state) noexcept
        {
            if (Storage::IsShared(state))
            {
                Storage::Retain(state);
            }
        }

        static void Release(const emex_string& state) noexcept
        {
            if (Storage::IsShared(state))
            {
                Storage::Release(state);
            }
        }

        emex_string state_{};
    };

    static_assert(sizeof(StringState) == sizeof(emex_string));
    static_assert(std::is_nothrow_copy_constructible_v<StringState>);
    static_assert(std::is_nothrow_move_constructible_v<StringState>);
}
