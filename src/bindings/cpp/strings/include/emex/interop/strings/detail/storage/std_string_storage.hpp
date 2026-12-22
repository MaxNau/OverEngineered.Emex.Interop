#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

#include <cassert>
#include <cstddef>
#include <string>
#include <utility>

namespace emex::interop
{
    // Storage model: a std::basic_string inside a reference-counted
    // detail::StringStorage. This is today's behaviour, unchanged, and
    // the control for the benchmark. See detail/string_state.hpp for the
    // storage model contract.
    class StdStringStorage
    {
    public:
        // Copies the characters. (nullptr, 0) gives an empty string.
        // May throw std::bad_alloc.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] static emex_string Create(
            const Char* data,
            std::size_t size)
        {
            assert(data != nullptr || size == 0);

            using String = std::basic_string<Char>;

            return Create(size == 0 ? String{} : String(data, size));
        }

        // Adopts value without copying its characters.
        // May throw std::bad_alloc.
        template<
            detail::SupportedStringUnit Char,
            typename Traits,
            typename Allocator>
        [[nodiscard]] static emex_string Create(
            std::basic_string<Char, Traits, Allocator> value)
        {
            return detail::MakeStorageToken(
                detail::MakeStringStorage(std::move(value)));
        }

        [[nodiscard]] static emex_string View(
            const emex_string& state) noexcept
        {
            if (detail::IsStorageToken(state))
            {
                return detail::GetStorage(state)->View();
            }

            return state;
        }

        [[nodiscard]] static bool IsOwned(
            const emex_string& state) noexcept
        {
            return detail::IsStorageToken(state);
        }

        // Every owned state of this model is shared storage.
        [[nodiscard]] static bool IsShared(
            const emex_string& state) noexcept
        {
            return detail::IsStorageToken(state);
        }

        static void Retain(const emex_string& state) noexcept
        {
            detail::AddReference(detail::GetStorage(state));
        }

        static void Release(const emex_string& state) noexcept
        {
            detail::ReleaseReference(detail::GetStorage(state));
        }
    };
}
