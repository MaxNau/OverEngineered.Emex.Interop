#include <gtest/gtest.h>

#include <emex/interop/string.h>
#include <emex/interop/strings/native_string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <string_view>

namespace
{
    using emex::interop::BorrowedNativeString;
    using emex::interop::NativeString;
    using emex::interop::StringEncoding;
    using emex::interop::StringMetadata;
    using emex::interop::StringOwnership;
    using emex::interop::detail::IsValidString;
    using emex::interop::detail::StorageTokenBit;

    StringMetadata MetadataOf(const NativeString& value)
    {
        return StringMetadata{ value.View().metadata };
    }

    // ============================================================
    // Pointer construction
    // ============================================================

    TEST(NativeStringPointerConstruction, NullPointerIsAbsent)
    {
        const char* text = nullptr;

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_EQ(value.View().data, nullptr);
        EXPECT_FALSE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringPointerConstruction, EmptyLiteralIsEmptyNotAbsent)
    {
        const NativeString value{ BorrowedNativeString{ "" } };

        EXPECT_TRUE(value.IsEmpty());
        EXPECT_FALSE(value.IsAbsent());
    }

    TEST(NativeStringPointerConstruction, PointsAtSource)
    {
        const char* text = "Hello";

        const NativeString value{ BorrowedNativeString{ text } };
        const auto view = value.View();

        EXPECT_EQ(view.data, text);
        EXPECT_EQ(view.length, 5u);
    }

    // ============================================================
    // Null termination
    // ============================================================

    TEST(NativeStringNullTermination, PointerIsNullTerminated)
    {
        const NativeString value{ BorrowedNativeString{ "Hello" } };

        EXPECT_TRUE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringNullTermination, StringIsNullTerminated)
    {
        const std::string text = "Hello";

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_TRUE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringNullTermination, EmptyStringIsNullTerminated)
    {
        const std::string text;

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_TRUE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringNullTermination, DefaultStringViewIsNullTerminated)
    {
        const NativeString value{ BorrowedNativeString{ std::string_view{} } };

        EXPECT_TRUE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringNullTermination, StringViewIsNotNullTerminated)
    {
        const std::string_view text{ "Hello", 3 };

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_FALSE(MetadataOf(value).IsNullTerminated());
    }

    TEST(NativeStringNullTermination, AbsentIsNotNullTerminated)
    {
        const NativeString value;

        EXPECT_FALSE(MetadataOf(value).IsNullTerminated());
    }

    // ============================================================
    // Encoding
    // ============================================================

    TEST(NativeStringEncoding, CharIsBorrowedUtf8)
    {
        const NativeString value{ BorrowedNativeString{ "Hello" } };

        EXPECT_EQ(MetadataOf(value).Encoding(), StringEncoding::Utf8);
        EXPECT_EQ(MetadataOf(value).Ownership(), StringOwnership::Borrowed);
    }

    TEST(NativeStringEncoding, Char8IsUtf8)
    {
        const NativeString value{
            BorrowedNativeString{ std::u8string_view{ u8"Hi" } } };

        EXPECT_EQ(MetadataOf(value).Encoding(), StringEncoding::Utf8);
        EXPECT_EQ(value.View().length, 2u);
    }

    TEST(NativeStringEncoding, Char16IsUtf16WithByteLength)
    {
        const std::u16string text{ u"Hello" };

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_EQ(MetadataOf(value).Encoding(), StringEncoding::Utf16);
        EXPECT_EQ(value.View().length, 10u);
    }

    TEST(NativeStringEncoding, Char32IsUtf32WithByteLength)
    {
        const std::u32string text{ U"Hi" };

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_EQ(MetadataOf(value).Encoding(), StringEncoding::Utf32);
        EXPECT_EQ(value.View().length, 8u);
    }

    TEST(NativeStringEncoding, WideStringUsesPlatformEncoding)
    {
        const std::wstring text{ L"Hi" };

        const NativeString value{ BorrowedNativeString{ text } };

        const StringEncoding expected = sizeof(wchar_t) == 2
            ? StringEncoding::Utf16
            : StringEncoding::Utf32;

        EXPECT_EQ(MetadataOf(value).Encoding(), expected);
        EXPECT_EQ(value.View().length, 2 * sizeof(wchar_t));

#if defined(_WIN32)
        EXPECT_EQ(MetadataOf(value).Encoding(), StringEncoding::Utf16);
#endif
    }

    // ============================================================
    // ABI validation
    // ============================================================

    TEST(NativeStringValidation, ProducedViewsAreValid)
    {
        const std::u16string utf16{ u"Hello" };
        const std::u32string utf32{ U"Hi" };
        const std::wstring wide{ L"Hi" };

        const NativeString values[] = {
            NativeString{},
            NativeString{ BorrowedNativeString{ "" } },
            NativeString{ BorrowedNativeString{ "Hello" } },
            NativeString{ BorrowedNativeString{ std::string_view{} } },
            NativeString{ BorrowedNativeString{ utf16 } },
            NativeString{ BorrowedNativeString{ utf32 } },
            NativeString{ BorrowedNativeString{ wide } }
        };

        for (const NativeString& value : values)
        {
            EXPECT_TRUE(IsValidString(value.View()));
        }
    }

    TEST(NativeStringValidation, RejectsStorageTokenBit)
    {
        auto view = NativeString{ BorrowedNativeString{ "Hello" } }.View();
        view.metadata |= StorageTokenBit;

        EXPECT_FALSE(IsValidString(view));
    }

    TEST(NativeStringValidation, RejectsEveryReservedBit)
    {
        const auto valid = NativeString{ BorrowedNativeString{ "Hello" } }.View();

        for (unsigned bit = 0; bit < 64; ++bit)
        {
            const std::uint64_t mask = std::uint64_t{ 1 } << bit;

            if ((mask & EMEX_STRING_RESERVED_MASK) == 0)
            {
                continue;
            }

            auto view = valid;
            view.metadata |= mask;

            EXPECT_FALSE(IsValidString(view)) << "bit " << bit;
        }
    }

    TEST(NativeStringValidation, RejectsUnknownEncoding)
    {
        for (const std::uint64_t encoding : { 3u, 4u, 255u })
        {
            auto view = NativeString{ BorrowedNativeString{ "Hello" } }.View();
            view.metadata =
                (view.metadata & ~EMEX_STRING_ENCODING_MASK) |
                (encoding << EMEX_STRING_ENCODING_SHIFT);

            EXPECT_FALSE(IsValidString(view)) << "encoding " << encoding;
        }
    }

    TEST(NativeStringValidation, RejectsUnknownOwnership)
    {
        auto view = NativeString{ BorrowedNativeString{ "Hello" } }.View();
        view.metadata |= EMEX_STRING_OWNERSHIP_MASK;

        EXPECT_FALSE(IsValidString(view));
    }

    TEST(NativeStringValidation, RejectsOddUtf16Length)
    {
        const std::u16string text{ u"Hello" };

        auto view = NativeString{ BorrowedNativeString{ text } }.View();
        view.length = 3;

        EXPECT_FALSE(IsValidString(view));
    }

    TEST(NativeStringValidation, RejectsMisalignedUtf16Data)
    {
        alignas(char16_t) const unsigned char buffer[8]{};
        const std::u16string text{ u"Hi" };

        auto view = NativeString{ BorrowedNativeString{ text } }.View();
        view.data = buffer + 1;

        EXPECT_FALSE(IsValidString(view));
    }

    TEST(NativeStringValidation, RejectsNullDataWithLength)
    {
        emex_string view{};
        view.length = 2;

        EXPECT_FALSE(IsValidString(view));
    }

    TEST(NativeStringValidation, RejectsNullDataMarkedNullTerminated)
    {
        emex_string view{};
        view.metadata = StringMetadata{}.WithNullTerminated(true).Value();

        EXPECT_FALSE(IsValidString(view));
    }

    // ============================================================
    // Metadata layout
    // ============================================================

    TEST(NativeStringMetadataLayout, MatchesCHeader)
    {
        const std::uint64_t value = StringMetadata{}
            .WithEncoding(StringEncoding::Utf32)
            .WithOwnership(StringOwnership::Shared)
            .WithNullTerminated(true)
            .Value();

        EXPECT_EQ(
            (value & EMEX_STRING_ENCODING_MASK) >> EMEX_STRING_ENCODING_SHIFT,
            EMEX_ENCODING_UTF32);

        EXPECT_EQ(
            (value & EMEX_STRING_OWNERSHIP_MASK) >> EMEX_STRING_OWNERSHIP_SHIFT,
            EMEX_STRING_OWNERSHIP_SHARED);

        EXPECT_EQ(
            (value & EMEX_STRING_NULL_TERMINATED_MASK) >> EMEX_STRING_NULL_TERMINATED_SHIFT,
            1u);

        EXPECT_EQ(value & EMEX_STRING_RESERVED_MASK, 0u);
    }
}
