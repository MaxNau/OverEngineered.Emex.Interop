#include <gtest/gtest.h>

#include <emex/interop/strings/native_string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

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
}
