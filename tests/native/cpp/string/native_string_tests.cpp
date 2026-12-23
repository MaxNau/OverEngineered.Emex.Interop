#include <gtest/gtest.h>

#include <emex/interop/strings/native_string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/owned_native_string.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <algorithm>
#include <array>
#include <span>
#include <random>
#include <vector>
#include <optional>

using namespace emex::interop;

namespace
{
    using emex::interop::BorrowedNativeString;
    using emex::interop::NativeString;
    using emex::interop::StringEncoding;
    using emex::interop::StringMetadata;
    using emex::interop::StringOwnership;

    // ============================================================
    // Construction
    // ============================================================

    TEST(NativeStringConstruction, DefaultConstruction)
    {
        const NativeString value;

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_TRUE(value.IsEmpty());
        EXPECT_FALSE(value.OwnsStorage());

        const auto view = value.View();

        EXPECT_EQ(view.data, nullptr);
        EXPECT_EQ(view.length, 0u);
    }

    TEST(NativeStringConstruction, ConstructionFromStringView)
    {
        const std::string_view text = "Hello";
        const BorrowedNativeString borrowed{ text };

        const NativeString value{ borrowed };
        const auto view = value.View();

        EXPECT_EQ(view.data, text.data());
        EXPECT_EQ(view.length, text.size());
        EXPECT_FALSE(value.OwnsStorage());
        EXPECT_FALSE(value.IsAbsent());
        EXPECT_FALSE(value.IsEmpty());
    }

    TEST(NativeStringConstruction, ConstructionFromString)
    {
        const std::string text = "Hello";
        const BorrowedNativeString borrowed{ text };

        const NativeString value{ borrowed };
        const auto view = value.View();

        EXPECT_EQ(view.data, text.data());
        EXPECT_EQ(view.length, text.size());
    }

    TEST(NativeStringConstruction, ConstructionFromEmptyString)
    {
        const std::string text;
        const BorrowedNativeString borrowed{ text };

        const NativeString value{ borrowed };

        EXPECT_TRUE(value.IsEmpty());
        EXPECT_FALSE(value.IsAbsent());
        EXPECT_NE(value.View().data, nullptr);
    }

    // ============================================================
    // Copy construction
    // ============================================================

    TEST(NativeStringCopyConstruction, CopiesBorrowedString)
    {
        const std::string_view text = "Hello";

        const NativeString original{ BorrowedNativeString{ text } };
        const NativeString copy{ original };

        EXPECT_EQ(copy.View().data, original.View().data);
        EXPECT_EQ(copy.View().length, original.View().length);
        EXPECT_EQ(copy.View().metadata, original.View().metadata);

        EXPECT_FALSE(copy.OwnsStorage());
    }

    TEST(NativeStringCopyConstruction, CopiesAbsentString)
    {
        const NativeString original;
        const NativeString copy{ original };

        EXPECT_TRUE(copy.IsAbsent());
        EXPECT_TRUE(copy.IsEmpty());
        EXPECT_FALSE(copy.OwnsStorage());
    }

    TEST(NativeStringCopyConstruction, OriginalRemainsValidAfterCopy)
    {
        const std::string_view text = "Hello";

        const NativeString original{ BorrowedNativeString{ text } };
        const NativeString copy{ original };

        EXPECT_EQ(original.View().data, text.data());
        EXPECT_EQ(original.View().length, text.size());

        EXPECT_EQ(copy.View().data, text.data());
        EXPECT_EQ(copy.View().length, text.size());
    }

    // ============================================================
    // Copy assignment
    // ============================================================

    TEST(NativeStringCopyAssignment, AssignsBorrowedString)
    {
        const std::string_view first = "First";
        const std::string_view second = "Second";

        const NativeString original{ BorrowedNativeString{ first } };
        NativeString destination{ BorrowedNativeString{ second } };

        destination = original;

        EXPECT_EQ(destination.View().data, first.data());
        EXPECT_EQ(destination.View().length, first.size());
    }

    TEST(NativeStringCopyAssignment, AssignsAbsentString)
    {
        const NativeString absent;
        NativeString destination{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        destination = absent;

        EXPECT_TRUE(destination.IsAbsent());
        EXPECT_TRUE(destination.IsEmpty());
        EXPECT_FALSE(destination.OwnsStorage());
    }

    TEST(NativeStringCopyAssignment, AssignsToAbsentString)
    {
        const NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        NativeString destination;

        destination = original;

        EXPECT_EQ(destination.View().data, original.View().data);
        EXPECT_EQ(destination.View().length, original.View().length);
    }

    TEST(NativeStringCopyAssignment, SelfAssignment)
    {
        const std::string_view text = "Hello";

        NativeString value{ BorrowedNativeString{ text } };

        const auto original = value.View();

        value = value;

        EXPECT_EQ(value.View().data, original.data);
        EXPECT_EQ(value.View().length, original.length);
        EXPECT_EQ(value.View().metadata, original.metadata);
    }

    TEST(NativeStringCopyAssignment, SelfAssignmentOfAbsentString)
    {
        NativeString value;

        value = value;

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_TRUE(value.IsEmpty());
    }

    // ============================================================
    // Move construction
    // ============================================================

    TEST(NativeStringMoveConstruction, MovesBorrowedString)
    {
        const std::string_view text = "Hello";

        NativeString original{ BorrowedNativeString{ text } };

        NativeString moved{ std::move(original) };

        EXPECT_EQ(moved.View().data, text.data());
        EXPECT_EQ(moved.View().length, text.size());

        EXPECT_TRUE(original.IsAbsent());
        EXPECT_TRUE(original.IsEmpty());
        EXPECT_FALSE(original.OwnsStorage());
    }

    TEST(NativeStringMoveConstruction, MovesAbsentString)
    {
        NativeString original;

        NativeString moved{ std::move(original) };

        EXPECT_TRUE(moved.IsAbsent());
        EXPECT_TRUE(original.IsAbsent());
    }

    // ============================================================
    // Move assignment
    // ============================================================

    TEST(NativeStringMoveAssignment, MovesBorrowedString)
    {
        const std::string_view first = "First";
        const std::string_view second = "Second";

        NativeString original{ BorrowedNativeString{ first } };
        NativeString destination{ BorrowedNativeString{ second } };

        destination = std::move(original);

        EXPECT_EQ(destination.View().data, first.data());
        EXPECT_EQ(destination.View().length, first.size());

        EXPECT_TRUE(original.IsAbsent());
    }

    TEST(NativeStringMoveAssignment, MovesIntoAbsentString)
    {
        const std::string_view text = "Hello";

        NativeString original{ BorrowedNativeString{ text } };
        NativeString destination;

        destination = std::move(original);

        EXPECT_EQ(destination.View().data, text.data());
        EXPECT_EQ(destination.View().length, text.size());

        EXPECT_TRUE(original.IsAbsent());
    }

    TEST(NativeStringMoveAssignment, MovesAbsentString)
    {
        NativeString original;
        NativeString destination{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        destination = std::move(original);

        EXPECT_TRUE(destination.IsAbsent());
        EXPECT_TRUE(original.IsAbsent());
    }

    TEST(NativeStringMoveAssignment, SelfMoveAssignment)
    {
        const std::string_view text = "Hello";

        NativeString value{ BorrowedNativeString{ text } };

        value = std::move(value);

        EXPECT_EQ(value.View().data, text.data());
        EXPECT_EQ(value.View().length, text.size());
    }

    TEST(NativeStringMoveAssignment, SelfMoveAssignmentOfAbsentString)
    {
        NativeString value;

        value = std::move(value);

        EXPECT_TRUE(value.IsAbsent());
    }

    // ============================================================
    // Borrowed assignment
    // ============================================================

    TEST(NativeStringBorrowedAssignment, ReplacesPreviousValue)
    {
        const std::string_view first = "First";
        const std::string_view second = "Second";

        NativeString value{ BorrowedNativeString{ first } };

        value = BorrowedNativeString{ second };

        EXPECT_EQ(value.View().data, second.data());
        EXPECT_EQ(value.View().length, second.size());
    }

    TEST(NativeStringBorrowedAssignment, AssignsEmptyString)
    {
        const std::string_view text{};

        NativeString value{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        value = BorrowedNativeString{ text };

        EXPECT_TRUE(value.IsEmpty());
        EXPECT_FALSE(value.IsAbsent());
    }

    TEST(NativeStringBorrowedAssignment, AssignsAbsentString)
    {
        NativeString value{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        value = BorrowedNativeString{};

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_TRUE(value.IsEmpty());
    }

    TEST(NativeStringBorrowedAssignment, RepeatedAssignment)
    {
        const std::string_view first = "First";
        const std::string_view second = "Second";
        const std::string_view third = "Third";

        NativeString value{ BorrowedNativeString{ first } };

        value = BorrowedNativeString{ second };
        EXPECT_EQ(value.View().data, second.data());

        value = BorrowedNativeString{ third };
        EXPECT_EQ(value.View().data, third.data());
        EXPECT_EQ(value.View().length, third.size());
    }

    // ============================================================
    // View
    // ============================================================

    TEST(NativeStringView, ReturnsOriginalPointer)
    {
        const std::string_view text = "Hello";

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_EQ(value.View().data, text.data());
    }

    TEST(NativeStringView, ReturnsOriginalLength)
    {
        const std::string_view text = "Hello";

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_EQ(value.View().length, text.size());
    }

    TEST(NativeStringView, PreservesEmbeddedNull)
    {
        const char text[] = { 'A', '\0', 'B' };

        const std::string_view source{ text, sizeof(text) };

        const NativeString value{ BorrowedNativeString{ source } };
        const auto view = value.View();

        EXPECT_EQ(view.data, text);
        EXPECT_EQ(view.length, 3u);
    }

    TEST(NativeStringView, PreservesUtf8ByteLength)
    {
        const std::string_view text{ "\xC3\xA9", 2 };

        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_EQ(value.View().length, 2u);
    }

    // ============================================================
    // Metadata
    // ============================================================

    TEST(NativeStringMetadata, PreservesBorrowedMetadata)
    {
        const std::string_view text = "Hello";

        const BorrowedNativeString borrowed{ text };
        const NativeString value{ borrowed };

        EXPECT_EQ(
            value.View().metadata,
            borrowed.View().metadata);
    }

    TEST(NativeStringMetadata, PreservesMetadataAfterCopy)
    {
        const NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        const NativeString copy{ original };

        EXPECT_EQ(
            copy.View().metadata,
            original.View().metadata);
    }

    TEST(NativeStringMetadata, PreservesMetadataAfterMove)
    {
        NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        const auto metadata = original.View().metadata;

        NativeString moved{ std::move(original) };

        EXPECT_EQ(moved.View().metadata, metadata);
    }

    TEST(NativeStringMetadata, PreservesMetadataAfterCopyAssignment)
    {
        const NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        NativeString destination;
        destination = original;

        EXPECT_EQ(
            destination.View().metadata,
            original.View().metadata);
    }

    TEST(NativeStringMetadata, PreservesMetadataAfterMoveAssignment)
    {
        NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        const auto metadata = original.View().metadata;

        NativeString destination;
        destination = std::move(original);

        EXPECT_EQ(destination.View().metadata, metadata);
    }

    // ============================================================
    // Ownership
    // ============================================================

    TEST(NativeStringOwnership, BorrowedStringDoesNotOwnStorage)
    {
        const NativeString value{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        EXPECT_FALSE(value.OwnsStorage());
    }

    TEST(NativeStringOwnership, DefaultStringDoesNotOwnStorage)
    {
        const NativeString value;

        EXPECT_FALSE(value.OwnsStorage());
    }

    // ============================================================
    // State
    // ============================================================

    TEST(NativeStringState, EmptyStringIsNotAbsent)
    {
        const std::string text;
        const NativeString value{ BorrowedNativeString{ text } };

        EXPECT_TRUE(value.IsEmpty());
        EXPECT_FALSE(value.IsAbsent());
    }

    TEST(NativeStringState, AbsentStringIsEmpty)
    {
        const NativeString value;

        EXPECT_TRUE(value.IsEmpty());
        EXPECT_TRUE(value.IsAbsent());
    }

    TEST(NativeStringState, MovedFromStringIsAbsent)
    {
        NativeString original{
            BorrowedNativeString{ std::string_view{ "Hello" } } };

        NativeString moved{ std::move(original) };

        EXPECT_TRUE(original.IsAbsent());
        EXPECT_TRUE(original.IsEmpty());
    }

    TEST(NativeStringState, EmptyStringRemainsPresentAfterCopy)
    {
        const std::string text;

        const NativeString original{ BorrowedNativeString{ text } };
        const NativeString copy{ original };

        EXPECT_TRUE(copy.IsEmpty());
        EXPECT_FALSE(copy.IsAbsent());
    }

    // ============================================================
    // Lifetime
    // ============================================================

    TEST(NativeStringLifetime, BorrowedStringDoesNotOwnSource)
    {
        const std::string text = "Hello";

        {
            const NativeString value{ BorrowedNativeString{ text } };

            EXPECT_FALSE(value.OwnsStorage());
            EXPECT_EQ(value.View().data, text.data());
        }

        EXPECT_EQ(text, "Hello");
    }

    TEST(NativeStringLifetime, CopyRemainsValidAfterOriginalDestruction)
    {
        const std::string text = "Hello";

        NativeString copy;

        {
            const NativeString original{ BorrowedNativeString{ text } };
            copy = original;
        }

        EXPECT_EQ(copy.View().data, text.data());
        EXPECT_EQ(copy.View().length, text.size());
    }

    namespace
    {
        template<typename Char>
        constexpr std::size_t InlineCapacity =
            offsetof(emex_string, metadata) / sizeof(Char) - 1;

        template<typename Char>
        std::basic_string<Char> MakeString(std::size_t size)
        {
            std::basic_string<Char> result;
            result.reserve(size);

            for (std::size_t i = 0; i < size; ++i)
            {
                result.push_back(static_cast<Char>(
                    (i * 37 + 11) % 127 + 1));
            }

            return result;
        }

        template<typename Char>
        std::basic_string<Char> MakeEmbeddedNullString()
        {
            return {
                static_cast<Char>('A'),
                Char{},
                static_cast<Char>('B'),
                Char{},
                static_cast<Char>('C')
            };
        }

        template<typename Char>
        void ExpectValue(
            const NativeString& value,
            const std::basic_string<Char>& expected)
        {
            ASSERT_TRUE(value.IsValid());
            ASSERT_TRUE(value.IsValid<Char>());
            ASSERT_TRUE(value.IsNullTerminated());

            EXPECT_EQ(value.Encoding(), detail::StringEncodingFor<Char>);
            EXPECT_EQ(value.Length(), expected.size() * sizeof(Char));
            EXPECT_FALSE(value.IsAbsent());
            EXPECT_EQ(value.IsEmpty(), expected.empty());

            const auto chars = value.AsChars<Char>();

            ASSERT_EQ(chars.size(), expected.size());

            EXPECT_TRUE(std::equal(
                chars.begin(), chars.end(), expected.begin()));

            ASSERT_NE(chars.data(), nullptr);
            EXPECT_EQ(chars.data()[chars.size()], Char{});

            const auto span = value.AsSpan();

            ASSERT_EQ(span.size(), expected.size() * sizeof(Char));

            const auto expectedBytes = std::as_bytes(
                std::span{ expected.data(), expected.size() });

            EXPECT_TRUE(std::equal(
                span.begin(), span.end(), expectedBytes.begin()));

            const auto optionalString = value.GetString<Char>();

            ASSERT_TRUE(optionalString.has_value());
            ASSERT_EQ(optionalString->size(), expected.size());
            EXPECT_TRUE(std::equal(
                optionalString->begin(), optionalString->end(), expected.begin()));

            const auto copiedString = value.ToString<Char>();
            ASSERT_EQ(copiedString.size(), expected.size());
            EXPECT_TRUE(std::equal(
                copiedString.begin(), copiedString.end(), expected.begin()));
        }

        template<typename Char>
        NativeString Adopt(const std::basic_string<Char>& source)
        {
            return NativeString{ OwnedNativeString{ source } };
        }

        template<typename Char>
        void VerifyAllLengths()
        {
            constexpr auto capacity = InlineCapacity<Char>;

            const std::array<std::size_t, 12> sizes{
                0,
                1,
                capacity > 0 ? capacity - 1 : 0,
                capacity,
                capacity + 1,
                capacity + 2,
                capacity + 3,
                capacity + 7,
                32,
                128,
                1024,
                4096
            };

            for (const auto size : sizes)
            {
                const auto expected = MakeString<Char>(size);
                auto value = Adopt(expected);

                SCOPED_TRACE(size);

                EXPECT_TRUE(value.OwnsStorage());
                ExpectValue(value, expected);
            }
        }

        template<typename Char>
        void VerifyCopyAndMove()
        {
            const std::array<std::size_t, 4> sizes{
                0,
                1,
                InlineCapacity<Char>,
                InlineCapacity<Char> +1
            };

            for (const auto size : sizes)
            {
                const auto expected = MakeString<Char>(size);

                SCOPED_TRACE(size);

                {
                    NativeString original = Adopt(expected);
                    NativeString copy{ original };

                    ExpectValue(original, expected);
                    ExpectValue(copy, expected);
                }

                {
                    NativeString original = Adopt(expected);
                    NativeString moved{ std::move(original) };

                    ExpectValue(moved, expected);
                }

                {
                    NativeString original = Adopt(expected);
                    NativeString destination;

                    destination = original;

                    ExpectValue(original, expected);
                    ExpectValue(destination, expected);
                }

                {
                    NativeString original = Adopt(expected);
                    NativeString destination;

                    destination = std::move(original);

                    ExpectValue(destination, expected);
                }
            }
        }

        template<typename Char>
        void VerifyCopyAssignmentTransitions()
        {
            const auto inlineValue = MakeString<Char>(InlineCapacity<Char>);
            const auto heapValue = MakeString<Char>(InlineCapacity<Char> +1);

            const std::array<std::pair<bool, bool>, 4> transitions{ {
                { true, true },
                { true, false },
                { false, true },
                { false, false }
            } };

            for (const auto [destinationInline, sourceInline] : transitions)
            {
                const auto& destinationExpected =
                    destinationInline ? inlineValue : heapValue;

                const auto& sourceExpected =
                    sourceInline ? inlineValue : heapValue;

                NativeString destination = Adopt(destinationExpected);
                NativeString source = Adopt(sourceExpected);

                destination = source;

                SCOPED_TRACE(destinationInline);
                SCOPED_TRACE(sourceInline);

                ExpectValue(destination, sourceExpected);
                ExpectValue(source, sourceExpected);
            }
        }

        template<typename Char>
        void VerifyMoveAssignmentTransitions()
        {
            const auto inlineValue = MakeString<Char>(InlineCapacity<Char>);
            const auto heapValue = MakeString<Char>(InlineCapacity<Char> +1);

            const std::array<std::pair<bool, bool>, 4> transitions{ {
                { true, true },
                { true, false },
                { false, true },
                { false, false }
            } };

            for (const auto [destinationInline, sourceInline] : transitions)
            {
                const auto& destinationExpected =
                    destinationInline ? inlineValue : heapValue;

                const auto& sourceExpected =
                    sourceInline ? inlineValue : heapValue;

                NativeString destination = Adopt(destinationExpected);
                NativeString source = Adopt(sourceExpected);

                destination = std::move(source);

                SCOPED_TRACE(destinationInline);
                SCOPED_TRACE(sourceInline);

                ExpectValue(destination, sourceExpected);
            }
        }
    }

    // Compile-time API and layout contracts.

    static_assert(sizeof(NativeString) == sizeof(emex_string));
    static_assert(std::is_nothrow_default_constructible_v<NativeString>);
    static_assert(std::is_nothrow_copy_constructible_v<NativeString>);
    static_assert(std::is_nothrow_copy_assignable_v<NativeString>);
    static_assert(std::is_nothrow_move_constructible_v<NativeString>);
    static_assert(std::is_nothrow_move_assignable_v<NativeString>);

    static_assert(std::is_default_constructible_v<OwnedNativeString>);
    static_assert(!std::is_copy_constructible_v<OwnedNativeString>);
    static_assert(!std::is_copy_assignable_v<OwnedNativeString>);
    static_assert(std::is_nothrow_move_constructible_v<OwnedNativeString>);
    static_assert(std::is_nothrow_move_assignable_v<OwnedNativeString>);

    // Construction and state.

    TEST(NativeString, DefaultConstruction)
    {
        NativeString value;

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_TRUE(value.IsEmpty());
        EXPECT_TRUE(value.IsValid());
        EXPECT_EQ(value.Length(), 0);
        EXPECT_FALSE(value.OwnsStorage());
    }

    TEST(NativeString, DefaultOwnedConstruction)
    {
        OwnedNativeString owned;

        EXPECT_TRUE(owned.IsAbsent());
        EXPECT_TRUE(owned.Empty());

        NativeString value{ std::move(owned) };

        EXPECT_TRUE(value.IsAbsent());
        EXPECT_FALSE(value.OwnsStorage());
    }

    TEST(NativeString, EmptyOwnedString)
    {
        NativeString value{ OwnedNativeString{ std::string{} } };

        EXPECT_FALSE(value.IsAbsent());
        EXPECT_TRUE(value.IsEmpty());
        EXPECT_TRUE(value.IsValid());
        EXPECT_TRUE(value.IsNullTerminated());
        EXPECT_TRUE(value.OwnsStorage());
        EXPECT_EQ(value.Length(), 0);
    }

    TEST(NativeString, EmptyStringIsDifferentFromAbsent)
    {
        NativeString absent;

        NativeString empty{ OwnedNativeString{ std::string{} } };

        EXPECT_TRUE(absent.IsAbsent());
        EXPECT_FALSE(empty.IsAbsent());

        EXPECT_TRUE(absent.IsEmpty());
        EXPECT_TRUE(empty.IsEmpty());

        EXPECT_NE(absent.IsAbsent(), empty.IsAbsent());
    }

    TEST(NativeString, OwnedConstructionAllCharacterTypes)
    {
        VerifyAllLengths<char>();
        VerifyAllLengths<char8_t>();
        VerifyAllLengths<char16_t>();
        VerifyAllLengths<char32_t>();
    }

    // SSO boundaries and heap transitions.

    TEST(NativeString, EveryInlineLength)
    {
        for (std::size_t size = 0; size <= InlineCapacity<char>; ++size)
        {
            const auto expected = MakeString<char>(size);
            auto value = Adopt(expected);

            SCOPED_TRACE(size);
            ExpectValue(value, expected);
            EXPECT_TRUE(value.OwnsStorage());
        }
    }

    TEST(NativeString, EveryInlineLengthUtf8)
    {
        for (std::size_t size = 0; size <= InlineCapacity<char8_t>; ++size)
        {
            const auto expected = MakeString<char8_t>(size);
            auto value = Adopt(expected);

            SCOPED_TRACE(size);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, EveryInlineLengthUtf16)
    {
        for (std::size_t size = 0; size <= InlineCapacity<char16_t>; ++size)
        {
            const auto expected = MakeString<char16_t>(size);
            auto value = Adopt(expected);

            SCOPED_TRACE(size);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, EveryInlineLengthUtf32)
    {
        for (std::size_t size = 0; size <= InlineCapacity<char32_t>; ++size)
        {
            const auto expected = MakeString<char32_t>(size);
            auto value = Adopt(expected);

            SCOPED_TRACE(size);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, FirstHeapLength)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +1);

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
        EXPECT_TRUE(value.OwnsStorage());
    }

    TEST(NativeString, LargeHeapLengths)
    {
        VerifyAllLengths<char>();
        VerifyAllLengths<char8_t>();
        VerifyAllLengths<char16_t>();
        VerifyAllLengths<char32_t>();
    }

    // Source independence.

    TEST(NativeString, InlineStringDoesNotBorrowSource)
    {
        auto source = MakeString<char>(InlineCapacity<char>);
        const auto expected = source;

        OwnedNativeString owned{ source };

        source.assign(source.size(), 'X');

        NativeString value{ std::move(owned) };

        ExpectValue(value, expected);
    }

    TEST(NativeString, HeapStringDoesNotBorrowSource)
    {
        auto source = MakeString<char>(InlineCapacity<char> +1);
        const auto expected = source;

        OwnedNativeString owned{ source };

        source.assign(source.size(), 'X');

        NativeString value{ std::move(owned) };

        ExpectValue(value, expected);
    }

    TEST(NativeString, InlineStringSurvivesSourceDestruction)
    {
        NativeString value;

        const auto expected = MakeString<char>(InlineCapacity<char>);

        {
            std::string source = expected;
            OwnedNativeString owned{ source };

            value = std::move(owned);
        }

        ExpectValue(value, expected);
    }

    TEST(NativeString, HeapStringSurvivesSourceDestruction)
    {
        NativeString value;

        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        {
            std::string source = expected;
            OwnedNativeString owned{ source };

            value = std::move(owned);
        }

        ExpectValue(value, expected);
    }

    // Copy construction and lifetime.

    TEST(NativeString, CopyConstruction)
    {
        VerifyCopyAndMove<char>();
        VerifyCopyAndMove<char8_t>();
        VerifyCopyAndMove<char16_t>();
        VerifyCopyAndMove<char32_t>();
    }

    TEST(NativeString, InlineCopyHasIndependentInlineStorage)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);
        NativeString copy{ original };

        EXPECT_NE(original.View().data, copy.View().data);

        ExpectValue(original, expected);
        ExpectValue(copy, expected);
    }

    TEST(NativeString, HeapCopyCanShareStorage)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(expected);
        NativeString copy{ original };

        EXPECT_EQ(original.View().data, copy.View().data);

        ExpectValue(original, expected);
        ExpectValue(copy, expected);
    }

    TEST(NativeString, InlineCopySurvivesOriginalDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString copy;

        {
            NativeString original = Adopt(expected);
            copy = original;
        }

        ExpectValue(copy, expected);
    }

    TEST(NativeString, HeapCopySurvivesOriginalDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString copy;

        {
            NativeString original = Adopt(expected);
            copy = original;
        }

        ExpectValue(copy, expected);
    }

    TEST(NativeString, OriginalSurvivesInlineCopyDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);

        {
            NativeString copy{ original };
            ExpectValue(copy, expected);
        }

        ExpectValue(original, expected);
    }

    TEST(NativeString, OriginalSurvivesHeapCopyDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(expected);

        {
            NativeString copy{ original };
            ExpectValue(copy, expected);
        }

        ExpectValue(original, expected);
    }

    // Copy assignment transitions.

    TEST(NativeString, CopyAssignmentAllStorageTransitions)
    {
        VerifyCopyAssignmentTransitions<char>();
        VerifyCopyAssignmentTransitions<char8_t>();
        VerifyCopyAssignmentTransitions<char16_t>();
        VerifyCopyAssignmentTransitions<char32_t>();
    }

    TEST(NativeString, CopyAssignmentOverwritesExistingHeap)
    {
        const auto first = MakeString<char>(InlineCapacity<char> +10);
        const auto second = MakeString<char>(InlineCapacity<char> +20);

        NativeString destination = Adopt(first);
        NativeString source = Adopt(second);

        destination = source;

        ExpectValue(destination, second);
        ExpectValue(source, second);
    }

    TEST(NativeString, CopyAssignmentOverwritesExistingInline)
    {
        const auto first = MakeString<char>(InlineCapacity<char>);
        const auto second = MakeString<char>(InlineCapacity<char> -1);

        NativeString destination = Adopt(first);
        NativeString source = Adopt(second);

        destination = source;

        ExpectValue(destination, second);
        ExpectValue(source, second);
    }

    TEST(NativeString, CopyAssignmentFromAbsent)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString destination = Adopt(expected);
        NativeString absent;

        destination = absent;

        EXPECT_TRUE(destination.IsAbsent());
        EXPECT_TRUE(destination.IsValid());
        EXPECT_FALSE(destination.OwnsStorage());
    }

    TEST(NativeString, CopyAssignmentFromEmpty)
    {
        NativeString destination{
            OwnedNativeString{ MakeString<char>(InlineCapacity<char> +10) }
        };

        NativeString empty{ OwnedNativeString{ std::string{} } };

        destination = empty;

        EXPECT_FALSE(destination.IsAbsent());
        EXPECT_TRUE(destination.IsEmpty());
        EXPECT_TRUE(destination.IsValid());
    }

    // Move construction and assignment.

    TEST(NativeString, MoveConstructionAllCharacterTypes)
    {
        VerifyCopyAndMove<char>();
        VerifyCopyAndMove<char8_t>();
        VerifyCopyAndMove<char16_t>();
        VerifyCopyAndMove<char32_t>();
    }

    TEST(NativeString, MoveAssignmentAllStorageTransitions)
    {
        VerifyMoveAssignmentTransitions<char>();
        VerifyMoveAssignmentTransitions<char8_t>();
        VerifyMoveAssignmentTransitions<char16_t>();
        VerifyMoveAssignmentTransitions<char32_t>();
    }

    TEST(NativeString, MoveAssignmentReleasesPreviousHeapValue)
    {
        const auto first = MakeString<char>(InlineCapacity<char> +10);
        const auto second = MakeString<char>(InlineCapacity<char> +20);

        NativeString destination = Adopt(first);
        NativeString source = Adopt(second);

        destination = std::move(source);

        ExpectValue(destination, second);
    }

    TEST(NativeString, MoveAssignmentFromAbsent)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString destination = Adopt(expected);
        NativeString source;

        destination = std::move(source);

        EXPECT_TRUE(destination.IsAbsent());
        EXPECT_TRUE(destination.IsValid());
        EXPECT_FALSE(destination.OwnsStorage());
    }

    TEST(NativeString, MoveAssignmentFromEmpty)
    {
        NativeString destination{
            OwnedNativeString{
                MakeString<char>(InlineCapacity<char> +10)
            }
        };

        NativeString source{ OwnedNativeString{ std::string{} } };

        destination = std::move(source);

        EXPECT_FALSE(destination.IsAbsent());
        EXPECT_TRUE(destination.IsEmpty());
        EXPECT_TRUE(destination.IsValid());
    }

    TEST(NativeString, MoveAssignmentFromTemporaryOwnedString)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    // Moved-from objects.

    TEST(NativeString, MovedFromOwnedStringCanBeReassigned)
    {
        const auto first = MakeString<char>(InlineCapacity<char>);
        const auto second = MakeString<char>(InlineCapacity<char> +10);

        OwnedNativeString source{ first };
        NativeString firstValue{ std::move(source) };

        source = OwnedNativeString{ second };

        NativeString secondValue{ std::move(source) };

        ExpectValue(firstValue, first);
        ExpectValue(secondValue, second);
    }

    TEST(NativeString, MovedFromNativeStringCanBeReassigned)
    {
        const auto first = MakeString<char>(InlineCapacity<char>);
        const auto second = MakeString<char>(InlineCapacity<char> +10);

        NativeString source = Adopt(first);
        NativeString destination{ std::move(source) };

        source = OwnedNativeString{ second };

        ExpectValue(destination, first);
        ExpectValue(source, second);
    }

    // Self-assignment.

    TEST(NativeString, SelfCopyAssignmentInline)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        value = value;

        ExpectValue(value, expected);
    }

    TEST(NativeString, SelfCopyAssignmentHeap)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        value = value;

        ExpectValue(value, expected);
    }

    TEST(NativeString, SelfMoveAssignmentInline)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        value = std::move(value);

        EXPECT_TRUE(value.IsValid());

        if (!value.IsAbsent())
        {
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, SelfMoveAssignmentHeap)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        value = std::move(value);

        EXPECT_TRUE(value.IsValid());

        if (!value.IsAbsent())
        {
            ExpectValue(value, expected);
        }
    }

    // Views and object addresses.

    TEST(NativeString, InlineViewPointsIntoOwner)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        const auto view = value.View();

        EXPECT_EQ(view.data, &value);

        ExpectValue(value, expected);
    }

    TEST(NativeString, HeapViewPointsToExternalStorage)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        const auto view = value.View();

        EXPECT_NE(view.data, &value);

        ExpectValue(value, expected);
    }

    TEST(NativeString, RepeatedInlineViewCreation)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        for (int i = 0; i < 1000; ++i)
        {
            const auto view = value.View();

            EXPECT_EQ(view.data, &value);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, RepeatedHeapViewCreation)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        const auto first = value.View();

        for (int i = 0; i < 1000; ++i)
        {
            const auto view = value.View();

            EXPECT_EQ(view.data, first.data);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, InlineViewAfterMoveConstruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);
        NativeString moved{ std::move(original) };

        const auto view = moved.View();

        EXPECT_EQ(view.data, &moved);
        ExpectValue(moved, expected);
    }

    TEST(NativeString, InlineViewAfterMoveAssignment)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);
        NativeString destination;

        destination = std::move(original);

        const auto view = destination.View();

        EXPECT_EQ(view.data, &destination);
        ExpectValue(destination, expected);
    }

    TEST(NativeString, InlineViewAfterCopyConstruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);
        NativeString copy{ original };

        EXPECT_EQ(original.View().data, &original);
        EXPECT_EQ(copy.View().data, &copy);

        ExpectValue(original, expected);
        ExpectValue(copy, expected);
    }

    // Conversions.

    TEST(NativeString, GetStringReturnsIndependentCopyInline)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        auto result = value.GetString<char>();

        ASSERT_TRUE(result.has_value());

        result->assign(result->size(), 'X');

        ExpectValue(value, expected);
    }

    TEST(NativeString, GetStringReturnsIndependentCopyHeap)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        auto result = value.GetString<char>();

        ASSERT_TRUE(result.has_value());

        result->assign(result->size(), 'X');

        ExpectValue(value, expected);
    }

    TEST(NativeString, ToStringReturnsIndependentCopyInline)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString value = Adopt(expected);

        auto result = value.ToString<char>();

        result.assign(result.size(), 'X');

        ExpectValue(value, expected);
    }

    TEST(NativeString, ToStringReturnsIndependentCopyHeap)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString value = Adopt(expected);

        auto result = value.ToString<char>();

        result.assign(result.size(), 'X');

        ExpectValue(value, expected);
    }

    TEST(NativeString, GetStringSupportsAllCharacterTypes)
    {
        const auto utf8 = MakeString<char8_t>(InlineCapacity<char8_t>);
        const auto utf16 = MakeString<char16_t>(InlineCapacity<char16_t>);
        const auto utf32 = MakeString<char32_t>(InlineCapacity<char32_t>);

        NativeString value8 = Adopt(utf8);
        NativeString value16 = Adopt(utf16);
        NativeString value32 = Adopt(utf32);

        ExpectValue(value8, utf8);
        ExpectValue(value16, utf16);
        ExpectValue(value32, utf32);
    }

    // Content edge cases.

    TEST(NativeString, EmbeddedNullCharacters)
    {
        const auto expected = MakeEmbeddedNullString<char>();

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, EmbeddedNullCharactersUtf16)
    {
        const auto expected = MakeEmbeddedNullString<char16_t>();

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, EmbeddedNullCharactersUtf32)
    {
        const auto expected = MakeEmbeddedNullString<char32_t>();

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, NonAsciiUtf8)
    {
        const std::string expected{
            "\xE2\x9C\x93\xF0\x9F\x8C\x8D", 7
        };

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, NonAsciiUtf16)
    {
        const std::u16string expected{
            u'\u03A9',
            u'\u4E2D',
            u'\u5B57',
            u'\u65E5'
        };

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, NonAsciiUtf32)
    {
        const std::u32string expected{
            U'\U0001F30D',
            U'\U0001F680',
            U'\U0001F4A1'
        };

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    TEST(NativeString, RepeatedCharacters)
    {
        for (std::size_t size = 0; size <= 256; ++size)
        {
            const std::string expected(size, 'A');

            NativeString value{ OwnedNativeString{ expected } };

            SCOPED_TRACE(size);
            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, AlternatingBytes)
    {
        std::string expected(128, '\0');

        for (std::size_t i = 0; i < expected.size(); ++i)
        {
            expected[i] = static_cast<char>(
                i % 2 == 0 ? 0x55 : 0xAA);
        }

        NativeString value{ OwnedNativeString{ expected } };

        ExpectValue(value, expected);
    }

    // Callback-style lifetime tests through the public API.
    // The callback receives a NativeString copy, not an internal state.

    TEST(NativeString, CallbackCanReadInlineCopy)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString owner = Adopt(expected);

        auto callback = [](NativeString argument,
            const std::string& expectedValue)
            {
                EXPECT_TRUE(argument.IsValid());
                EXPECT_EQ(argument.AsChars<char>(), expectedValue);
            };

        callback(owner, expected);

        ExpectValue(owner, expected);
    }

    TEST(NativeString, CallbackCanReadHeapCopy)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString owner = Adopt(expected);

        auto callback = [](NativeString argument,
            const std::string& expectedValue)
            {
                EXPECT_TRUE(argument.IsValid());
                EXPECT_EQ(argument.AsChars<char>(), expectedValue);
            };

        callback(owner, expected);

        ExpectValue(owner, expected);
    }

    TEST(NativeString, RetainedInlineCallbackCopySurvivesOwnerDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString retained;

        {
            NativeString owner = Adopt(expected);

            auto callback = [&retained](NativeString argument)
                {
                    retained = std::move(argument);
                };

            callback(owner);
        }

        ExpectValue(retained, expected);
    }

    TEST(NativeString, RetainedHeapCallbackCopySurvivesOwnerDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString retained;

        {
            NativeString owner = Adopt(expected);

            auto callback = [&retained](NativeString argument)
                {
                    retained = std::move(argument);
                };

            callback(owner);
        }

        ExpectValue(retained, expected);
    }

    // Stress and destruction order.

    TEST(NativeString, RepeatedInlineCopyAndDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);

        for (int i = 0; i < 10000; ++i)
        {
            NativeString first{ original };
            NativeString second{ first };
            NativeString third{ second };

            ExpectValue(first, expected);
            ExpectValue(second, expected);
            ExpectValue(third, expected);
        }

        ExpectValue(original, expected);
    }

    TEST(NativeString, RepeatedHeapCopyAndDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(expected);

        for (int i = 0; i < 10000; ++i)
        {
            NativeString first{ original };
            NativeString second{ first };
            NativeString third{ second };

            ExpectValue(first, expected);
            ExpectValue(second, expected);
            ExpectValue(third, expected);
        }

        ExpectValue(original, expected);
    }

    TEST(NativeString, RepeatedInlineMoveAndDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char>);

        NativeString original = Adopt(expected);

        for (int i = 0; i < 10000; ++i)
        {
            NativeString first{ original };
            NativeString second{ std::move(first) };
            NativeString third;

            third = std::move(second);

            ExpectValue(third, expected);
        }

        ExpectValue(original, expected);
    }

    TEST(NativeString, RepeatedHeapMoveAndDestruction)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(expected);

        for (int i = 0; i < 10000; ++i)
        {
            NativeString first{ original };
            NativeString second{ std::move(first) };
            NativeString third;

            third = std::move(second);

            ExpectValue(third, expected);
        }

        ExpectValue(original, expected);
    }

    TEST(NativeString, ManySharedCopiesDestroyedInDifferentOrder)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(expected);

        std::vector<NativeString> copies;
        copies.reserve(256);

        for (int i = 0; i < 256; ++i)
        {
            copies.emplace_back(original);
        }

        for (std::size_t i = 0; i < copies.size(); i += 2)
        {
            ExpectValue(copies[i], expected);
        }

        for (std::size_t i = 1; i < copies.size(); i += 2)
        {
            ExpectValue(copies[i], expected);
        }

        copies.erase(copies.begin(), copies.begin() + 128);

        ExpectValue(original, expected);
    }

    TEST(NativeString, RepeatedConstructionAndDestruction)
    {
        for (int i = 0; i < 10000; ++i)
        {
            const auto size = i % 2 == 0
                ? InlineCapacity<char>
                : InlineCapacity<char> +10;

            const auto expected = MakeString<char>(size);

            NativeString value{ OwnedNativeString{ expected } };

            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, AlternatingInlineAndHeapAssignments)
    {
        NativeString value;

        for (int i = 0; i < 10000; ++i)
        {
            const auto size = i % 2 == 0
                ? InlineCapacity<char>
                : InlineCapacity<char> +10;

            const auto expected = MakeString<char>(size);

            value = OwnedNativeString{ expected };

            ExpectValue(value, expected);
        }
    }

    TEST(NativeString, RepeatedCopyAndMoveAssignments)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString source = Adopt(expected);
        NativeString destination;

        for (int i = 0; i < 10000; ++i)
        {
            destination = source;
            ExpectValue(destination, expected);

            NativeString temporary{ source };
            destination = std::move(temporary);

            ExpectValue(destination, expected);
        }

        ExpectValue(source, expected);
    }

    TEST(NativeString, IndependentCopiesRemainValidAfterRepeatedAssignments)
    {
        const auto first = MakeString<char>(InlineCapacity<char>);
        const auto second = MakeString<char>(InlineCapacity<char> +10);

        NativeString original = Adopt(first);
        NativeString copy{ original };

        for (int i = 0; i < 1000; ++i)
        {
            original = OwnedNativeString{
                i % 2 == 0 ? second : first
            };

            ExpectValue(copy, first);
        }
    }

    TEST(NativeString, MultipleOwnersOutliveOriginalInDifferentOrders)
    {
        const auto expected = MakeString<char>(InlineCapacity<char> +10);

        NativeString first;
        NativeString second;
        NativeString third;

        {
            NativeString original = Adopt(expected);

            first = original;
            second = original;
            third = original;
        }

        ExpectValue(third, expected);
        ExpectValue(first, expected);
        ExpectValue(second, expected);

        first = NativeString{};
        ExpectValue(second, expected);
        ExpectValue(third, expected);

        second = NativeString{};
        ExpectValue(third, expected);
    }

    // Deterministic randomized operation sequences. These exercise combinations
    // of construction, replacement, copy, move, and destruction rather than
    // testing each operation only in isolation.

    namespace
    {
        template<typename Char>
        void VerifyRandomizedStateTransitions(std::uint64_t seed)
        {
            constexpr std::size_t slotCount = 12;
            constexpr std::size_t operationCount = 750;

            std::array<NativeString, slotCount> values{};
            std::array<std::optional<std::basic_string<Char>>, slotCount>
                expected{};

            std::mt19937_64 random{ seed };

            const auto nextIndex = [&]() -> std::size_t
                {
                    return static_cast<std::size_t>(
                        random() % slotCount);
                };

            const auto makeRandomString = [&]() -> std::basic_string<Char>
                {
                    constexpr auto capacity = InlineCapacity<Char>;

                    const std::array<std::size_t, 10> lengths{
                        0,
                        1,
                        capacity > 0 ? capacity - 1 : 0,
                        capacity,
                        capacity + 1,
                        capacity + 2,
                        31,
                        32,
                        127,
                        static_cast<std::size_t>(random() % 513)
                    };

                    return MakeString<Char>(
                        lengths[static_cast<std::size_t>(
                            random() % lengths.size())]);
                };

            const auto verifyAll = [&]()
                {
                    for (std::size_t i = 0; i < slotCount; ++i)
                    {
                        SCOPED_TRACE(i);

                        ASSERT_TRUE(values[i].IsValid());

                        if (expected[i].has_value())
                        {
                            ExpectValue(values[i], *expected[i]);
                        }
                        else
                        {
                            EXPECT_TRUE(values[i].IsAbsent());
                            EXPECT_TRUE(values[i].IsEmpty());
                            EXPECT_FALSE(values[i].OwnsStorage());
                        }
                    }
                };

            for (std::size_t operation = 0;
                operation < operationCount;
                ++operation)
            {
                const auto destination = nextIndex();
                const auto source = nextIndex();

                SCOPED_TRACE("Randomized state transition:");
                SCOPED_TRACE("Seed: " + std::to_string(seed));
                SCOPED_TRACE("Operation index: " + std::to_string(operation));
                SCOPED_TRACE("Destination slot: " + std::to_string(destination));
                SCOPED_TRACE("Source slot: " + std::to_string(source));

                const auto action = random() % 5;

                SCOPED_TRACE("Operation: " + std::string(
                    action == 0 ? "Create owned string" :
                    action == 1 ? "Copy-assign source into destination" :
                    action == 2 ? "Move-assign source into destination" :
                    action == 3 ? "Copy-construct temporary from source" :
                    "Move-construct temporary and move it back"));

                switch (action)
                {
                case 0:
                {
                    auto text = makeRandomString();

                    values[destination] =
                        NativeString{ OwnedNativeString{ text } };

                    expected[destination] = std::move(text);
                    break;
                }

                case 1:
                {
                    values[destination] = values[source];
                    expected[destination] = expected[source];
                    break;
                }

                case 2:
                {
                    if (destination != source)
                    {
                        values[destination] =
                            std::move(values[source]);

                        expected[destination] =
                            std::move(expected[source]);

                        expected[source].reset();
                    }
                    break;
                }

                case 3:
                {
                    NativeString copy{ values[source] };

                    ASSERT_TRUE(copy.IsValid());

                    if (expected[source].has_value())
                    {
                        ExpectValue(copy, *expected[source]);
                    }
                    else
                    {
                        EXPECT_TRUE(copy.IsAbsent());
                    }
                    break;
                }

                case 4:
                {
                    auto movedExpected = std::move(expected[source]);
                    expected[source].reset();

                    NativeString moved{ std::move(values[source]) };

                    ASSERT_TRUE(moved.IsValid());

                    if (movedExpected.has_value())
                    {
                        ExpectValue(moved, *movedExpected);
                    }
                    else
                    {
                        EXPECT_TRUE(moved.IsAbsent());
                    }

                    // Reassign the moved value to its original slot. This
                    // checks that the moved-from object remains reusable.
                    values[source] = std::move(moved);
                    expected[source] = std::move(movedExpected);
                    break;
                }
                }

                verifyAll();
            }
        }
    }

    TEST(NativeStringStress, RandomizedOperationsChar)
    {
        VerifyRandomizedStateTransitions<char>(0x8A51D3C7ULL);
    }

    TEST(NativeStringStress, RandomizedOperationsChar8)
    {
        VerifyRandomizedStateTransitions<char8_t>(0x8A51D3C8ULL);
    }

    TEST(NativeStringStress, RandomizedOperationsChar16)
    {
        VerifyRandomizedStateTransitions<char16_t>(0x8A51D3C9ULL);
    }

    TEST(NativeStringStress, RandomizedOperationsChar32)
    {
        VerifyRandomizedStateTransitions<char32_t>(0x8A51D3CAULL);
    }

    template<typename Char>
    void VerifyVectorRelocation()
    {
        std::vector<NativeString> values;
        std::vector<std::basic_string<Char>> expected;

        values.reserve(1);
        expected.reserve(1);

        for (std::size_t i = 0; i < 128; ++i)
        {
            const auto size = (i % 3 == 0)
                ? InlineCapacity<Char>
                : (i % 3 == 1)
                ? InlineCapacity<Char> +1
                : static_cast<std::size_t>(i * 3);

            expected.push_back(MakeString<Char>(size));
            values.push_back(Adopt(expected.back()));

            ASSERT_EQ(values.size(), expected.size());

            for (std::size_t j = 0; j < values.size(); ++j)
            {
                SCOPED_TRACE(i);
                SCOPED_TRACE(j);
                ExpectValue(values[j], expected[j]);
            }
        }
    }

    TEST(NativeStringStress, VectorReallocationPreservesInlineAndHeapChar)
    {
        VerifyVectorRelocation<char>();
    }

    TEST(NativeStringStress, VectorReallocationPreservesInlineAndHeapChar8)
    {
        VerifyVectorRelocation<char8_t>();
    }

    TEST(NativeStringStress, VectorReallocationPreservesInlineAndHeapChar16)
    {
        VerifyVectorRelocation<char16_t>();
    }

    TEST(NativeStringStress, VectorReallocationPreservesInlineAndHeapChar32)
    {
        VerifyVectorRelocation<char32_t>();
    }
}
