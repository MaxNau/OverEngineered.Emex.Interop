#pragma once

#include <emex/interop/string.h>

#include <cstddef>
#include <type_traits>

namespace emex::interop::detail
{
    using StringEncodingType = decltype(emex_string{}.encoding);

    template<typename Char>
    inline constexpr StringEncodingType StringEncoding =
        static_cast<StringEncodingType>(0);

    template<>
    inline constexpr StringEncodingType StringEncoding<char> =
        static_cast<StringEncodingType>(EMEX_ENCODING_UTF8);

    template<>
    inline constexpr StringEncodingType StringEncoding<char8_t> =
        static_cast<StringEncodingType>(EMEX_ENCODING_UTF8);

    template<>
    inline constexpr StringEncodingType StringEncoding<char16_t> =
        static_cast<StringEncodingType>(EMEX_ENCODING_UTF16);

    template<>
    inline constexpr StringEncodingType StringEncoding<char32_t> =
        static_cast<StringEncodingType>(EMEX_ENCODING_UTF32);

    template<typename Char>
    concept SupportedStringUnit =
        std::is_same_v<Char, char> ||
        std::is_same_v<Char, char8_t> ||
        std::is_same_v<Char, char16_t> ||
        std::is_same_v<Char, char32_t>;

    inline constexpr StringEncodingType NativeStringStorageEncoding =
        static_cast<StringEncodingType>(255);

    template<SupportedStringUnit Char>
    [[nodiscard]] inline emex_string MakeStringView(
        const Char* data,
        std::size_t size) noexcept
    {
        emex_string view{};

        view.data = reinterpret_cast<decltype(view.data)>(data);
        view.length = static_cast<decltype(view.length)>(size * sizeof(Char));
        view.encoding = StringEncoding<Char>;

        return view;
    }
}
