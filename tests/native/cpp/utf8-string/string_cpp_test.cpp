#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <emex/interop/strings/utf8_string.hpp>

namespace
{
    using emex::interop::BorrowUtf8String;

    template<typename T>
    concept Borrowable = requires(T && value)
    {
        BorrowUtf8String(std::forward<T>(value));
    };

    // ABI layout
    static_assert(std::is_standard_layout_v<emex_utf8_string>);
    static_assert(std::is_trivially_copyable_v<emex_utf8_string>);
    static_assert(offsetof(emex_utf8_string, data) == 0);
    static_assert(offsetof(emex_utf8_string, length) == sizeof(const char*));
    static_assert(
        sizeof(emex_utf8_string) == sizeof(const char*) + sizeof(std::size_t));

    // Lifetime rules
    static_assert(Borrowable<std::string&>);
    static_assert(Borrowable<const std::string&>);
    static_assert(Borrowable<std::u8string&>);
    static_assert(Borrowable<std::string_view>);
    static_assert(!Borrowable<std::string>);
    static_assert(!Borrowable<std::u8string>);
}

TEST(Utf8String, BorrowsString)
{
    const std::string text = "Hello";

    const auto value = BorrowUtf8String(text);

    EXPECT_EQ(value.data, text.data());
    EXPECT_EQ(value.length, text.size());
}

TEST(Utf8String, BorrowsStringView)
{
    constexpr std::string_view text = "Hello";

    const auto value = BorrowUtf8String(text);

    EXPECT_EQ(value.data, text.data());
    EXPECT_EQ(value.length, text.size());
}

TEST(Utf8String, BorrowsUtf8String)
{
    const std::u8string text = u8"Hello";

    const auto value = BorrowUtf8String(text);

    EXPECT_EQ(value.data, reinterpret_cast<const char*>(text.data()));
    EXPECT_EQ(value.length, text.size());
}

TEST(Utf8String, LengthIsInBytes)
{
    const std::u8string text = u8"\u00E9";

    const auto value = BorrowUtf8String(text);

    EXPECT_EQ(value.length, 2u);
}

TEST(Utf8String, PreservesEmbeddedNull)
{
    const std::string text("a\0b", 3);

    const auto value = BorrowUtf8String(text);

    EXPECT_EQ(value.data, text.data());
    EXPECT_EQ(value.length, 3u);
}

TEST(Utf8String, EmptyStringIsPresent)
{
    const std::string text;

    const auto value = BorrowUtf8String(text);

    EXPECT_NE(value.data, nullptr);
    EXPECT_EQ(value.length, 0u);
}

TEST(Utf8String, DefaultStringViewIsAbsent)
{
    const auto value = BorrowUtf8String(std::string_view{});

    EXPECT_EQ(value.data, nullptr);
    EXPECT_EQ(value.length, 0u);
}
