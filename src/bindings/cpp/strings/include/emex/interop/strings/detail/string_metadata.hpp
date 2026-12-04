#pragma once

#include <emex/interop/string.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace emex::interop
{
    enum class StringEncoding : std::uint8_t
    {
        Utf8 = EMEX_ENCODING_UTF8,
        Utf16 = EMEX_ENCODING_UTF16,
        Utf32 = EMEX_ENCODING_UTF32
    };

    enum class StringOwnership : std::uint8_t
    {
        Borrowed = EMEX_STRING_OWNERSHIP_BORROWED,
        Owned = EMEX_STRING_OWNERSHIP_OWNED,
        Shared = EMEX_STRING_OWNERSHIP_SHARED
    };

    // Returns 0 for a value outside StringEncoding.
    [[nodiscard]]
    constexpr std::size_t CodeUnitSize(StringEncoding encoding) noexcept
    {
        switch (encoding)
        {
        case StringEncoding::Utf8:
            return 1;
        case StringEncoding::Utf16:
            return 2;
        case StringEncoding::Utf32:
            return 4;
        }

        return 0;
    }

    class StringMetadata
    {
    public:
        constexpr StringMetadata() noexcept = default;

        explicit constexpr StringMetadata(std::uint64_t value) noexcept
            : value_(value)
        {
        }

        // Meaningful only when IsValid() is true.
        [[nodiscard]]
        constexpr StringEncoding Encoding() const noexcept
        {
            return static_cast<StringEncoding>(
                GetField(EncodingMask, EncodingShift));
        }

        // Meaningful only when IsValid() is true.
        [[nodiscard]]
        constexpr StringOwnership Ownership() const noexcept
        {
            return static_cast<StringOwnership>(
                GetField(OwnershipMask, OwnershipShift));
        }

        [[nodiscard]]
        constexpr bool IsNullTerminated() const noexcept
        {
            return GetField(NullTerminatedMask, NullTerminatedShift) != 0;
        }

        // True when the encoding and ownership are defined values
        // and every reserved bit is zero.
        [[nodiscard]]
        constexpr bool IsValid() const noexcept
        {
            const std::uint64_t encoding =
                GetField(EncodingMask, EncodingShift);

            const std::uint64_t ownership =
                GetField(OwnershipMask, OwnershipShift);

            const bool validEncoding =
                encoding == EMEX_ENCODING_UTF8 ||
                encoding == EMEX_ENCODING_UTF16 ||
                encoding == EMEX_ENCODING_UTF32;

            const bool validOwnership =
                ownership == EMEX_STRING_OWNERSHIP_BORROWED ||
                ownership == EMEX_STRING_OWNERSHIP_OWNED ||
                ownership == EMEX_STRING_OWNERSHIP_SHARED;

            return (value_ & ReservedMask) == 0 &&
                validEncoding &&
                validOwnership;
        }

        [[nodiscard]]
        constexpr StringMetadata WithEncoding(StringEncoding value) const noexcept
        {
            return SetField(EncodingMask, EncodingShift,
                static_cast<std::uint64_t>(value));
        }

        [[nodiscard]]
        constexpr StringMetadata WithOwnership(StringOwnership value) const noexcept
        {
            return SetField(OwnershipMask, OwnershipShift,
                static_cast<std::uint64_t>(value));
        }

        [[nodiscard]]
        constexpr StringMetadata WithNullTerminated(bool value) const noexcept
        {
            return SetField(NullTerminatedMask, NullTerminatedShift,
                static_cast<std::uint64_t>(value));
        }

        [[nodiscard]]
        constexpr std::uint64_t Value() const noexcept
        {
            return value_;
        }

    private:
        static constexpr std::uint64_t EncodingMask = EMEX_STRING_ENCODING_MASK;
        static constexpr unsigned EncodingShift = EMEX_STRING_ENCODING_SHIFT;

        static constexpr std::uint64_t OwnershipMask = EMEX_STRING_OWNERSHIP_MASK;
        static constexpr unsigned OwnershipShift = EMEX_STRING_OWNERSHIP_SHIFT;

        static constexpr std::uint64_t NullTerminatedMask = EMEX_STRING_NULL_TERMINATED_MASK;
        static constexpr unsigned NullTerminatedShift = EMEX_STRING_NULL_TERMINATED_SHIFT;

        static constexpr std::uint64_t ReservedMask = EMEX_STRING_RESERVED_MASK;

        [[nodiscard]]
        constexpr std::uint64_t GetField(
            std::uint64_t mask,
            unsigned shift) const noexcept
        {
            return (value_ & mask) >> shift;
        }

        [[nodiscard]]
        constexpr StringMetadata SetField(
            std::uint64_t mask,
            unsigned shift,
            std::uint64_t field) const noexcept
        {
            return StringMetadata{
                (value_ & ~mask) | ((field << shift) & mask)
            };
        }

        std::uint64_t value_{};
    };

    static_assert(sizeof(StringMetadata) == sizeof(std::uint64_t));
    static_assert(std::is_trivially_copyable_v<StringMetadata>);

    // Zero-initialized metadata is a valid borrowed UTF-8 string.
    static_assert(StringMetadata{}.IsValid());
    static_assert(StringMetadata{}.Encoding() == StringEncoding::Utf8);
    static_assert(StringMetadata{}.Ownership() == StringOwnership::Borrowed);
}
