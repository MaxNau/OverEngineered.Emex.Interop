#include <gtest/gtest.h>

#include <cstring>
#include <string>
#include <string_view>
#include <type_traits>

#include <emex/interop/string.hpp>

static_assert(std::is_standard_layout_v<emex_utf8_string>);
static_assert(std::is_trivially_copyable_v<emex_utf8_string>);

TEST(Utf8String, HasStandardLayout)
{
    EXPECT_TRUE(std::is_standard_layout_v<emex_utf8_string>);
}

TEST(Utf8String, IsTriviallyCopyable)
{
    EXPECT_TRUE(std::is_trivially_copyable_v<emex_utf8_string>);
}

TEST(Utf8String, StoresDataAndLength)
{
    constexpr char text[] = "Hello";

    const emex_utf8_string value{
        text,
        sizeof(text) - 1
    };

    EXPECT_EQ(value.data, text);
    EXPECT_EQ(value.length, 5);
    EXPECT_EQ(std::memcmp(value.data, "Hello", value.length), 0);
}

TEST(Utf8String, MakeFromStringView)
{
    const std::string text = "Hello";

    const auto value =
        emex::interop::MakeUtf8String(std::string_view(text));

    EXPECT_EQ(value.data, text.data());
    EXPECT_EQ(value.length, text.size());
}

TEST(Utf8String, MakeFromUtf8StringView)
{
    const std::u8string text = u8"Hello";

    const auto value =
        emex::interop::MakeUtf8String(std::u8string_view(text));

    EXPECT_EQ(
        value.data,
        reinterpret_cast<const char*>(text.data()));

    EXPECT_EQ(value.length, text.size());
}
