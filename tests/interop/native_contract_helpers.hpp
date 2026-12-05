#pragma once

#include <emex/interop/strings/utf8_string.hpp>

#include <concepts>
#include <type_traits>
#include <utility>

namespace emex::test
{
    template<typename T>
    concept Utf8Source = requires(T&& value)
    {
        emex::interop::BorrowUtf8String(std::forward<T>(value));
    };

    template<Utf8Source T>
    [[nodiscard]] emex_utf8_string ToAbiField(T&& value) noexcept
    {
        return emex::interop::BorrowUtf8String(std::forward<T>(value));
    }

    [[nodiscard]] inline emex_utf8_string ToAbiField(emex_utf8_string value) noexcept
    {
        return value;
    }

    template<typename T>
        requires std::is_integral_v<T>
    [[nodiscard]] T ToAbiField(T value) noexcept
    {
        return value;
    }

    template<typename Abi, typename... Fields>
        requires std::is_aggregate_v<Abi>
            && std::constructible_from<Abi, decltype(ToAbiField(std::declval<Fields>()))...>
    [[nodiscard]] Abi MakeAbi(Fields&&... fields) noexcept
    {
        return Abi{ ToAbiField(std::forward<Fields>(fields))... };
    }
}
