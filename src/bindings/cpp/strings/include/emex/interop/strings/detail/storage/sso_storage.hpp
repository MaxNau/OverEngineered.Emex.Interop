#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>
#include <emex/interop/strings/detail/storage/single_block_storage.hpp>
#include <emex/interop/strings/config.hpp>
#include <bit>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace emex::interop::detail
{
    // Short strings live in the first bytes of the state itself: the
    // data and length fields, which are free because the characters
    // are not pointed to. That is 16 bytes on 64-bit, enough for 15
    // UTF-8 units, 7 UTF-16 units or 3 UTF-32 units plus a terminator,
    // the same capacity as MSVC's std::string.
    inline constexpr std::size_t InlineBytes = offsetof(emex_string, metadata);

    template<typename Char>
    inline constexpr std::size_t InlineCapacity = InlineBytes / sizeof(Char) - 1;

    // The byte length of an inline string, in the top byte of the
    // metadata, which is reserved. Read it with a single shift.
    inline constexpr unsigned InlineLengthShift = 56;
    inline constexpr std::uint64_t InlineLengthMask = UINT64_C(0xFF) << InlineLengthShift;

    static_assert((InlineLengthMask& EMEX_STRING_RESERVED_MASK) == InlineLengthMask,
        "The inline length must be in reserved metadata bits.");

    static_assert((InlineLengthMask& PrivateBits) == 0,
        "The inline length must not overlap the private markers.");

    static_assert(InlineBytes == 8 || InlineBytes == 16,
        "The inline area is expected to be 8 or 16 bytes.");

    static_assert(InlineBytes % sizeof(char32_t) == 0 &&
        InlineBytes >= 2 * sizeof(char32_t),
        "The inline area must hold at least one UTF-32 unit and a terminator.");

    static_assert(alignof(emex_string) >= alignof(char32_t),
        "The inline area must be aligned for every unit type.");

    static_assert(std::endian::native == std::endian::little,
        "The inline packing assumes little-endian byte order.");

    struct InlineWords
    {
        std::uint64_t low;
        std::uint64_t high;
    };

    template<typename T>
    [[nodiscard]] inline std::uint64_t LoadUnaligned(
        const unsigned char* source) noexcept
    {
        T value;
        std::memcpy(&value, source, sizeof(T));

        return value;
    }

    // The first bytes of a short string as two words, built in registers
    // from fixed-size loads that never read outside
    // [source, source + bytes). Requires bytes < InlineBytes.
    //
    // The state is then written with full-width stores. Narrow stores
    // into the state followed by a full-width read of it, which every
    // copy and move does, cannot be forwarded by the CPU and stall.
    [[nodiscard]] inline InlineWords PackInlineBytes(
        const void* source,
        std::size_t bytes) noexcept
    {
        assert(bytes < InlineBytes);

        const auto* p = static_cast<const unsigned char*>(source);

        if (bytes >= 8)
        {
            // Bytes [8, bytes) sit in tail at byte offset 16 - bytes.
            const std::uint64_t low = LoadUnaligned<std::uint64_t>(p);
            const std::uint64_t tail = LoadUnaligned<std::uint64_t>(p + bytes - 8);

            return { low, (tail >> ((15 - bytes) * 8)) >> 8 };
        }

        if (bytes >= 4)
        {
            const std::uint64_t head = LoadUnaligned<std::uint32_t>(p);
            const std::uint64_t tail = LoadUnaligned<std::uint32_t>(p + bytes - 4);

            return { head | (tail << ((bytes - 4) * 8)), 0 };
        }

        if (bytes >= 2)
        {
            const std::uint64_t head = LoadUnaligned<std::uint16_t>(p);
            const std::uint64_t tail = LoadUnaligned<std::uint16_t>(p + bytes - 2);

            return { head | (tail << ((bytes - 2) * 8)), 0 };
        }

        if (bytes == 1)
        {
            return { p[0], 0 };
        }

        return { 0, 0 };
    }
}

namespace emex::interop
{
    // Storage model: short strings inline in the 24-byte state, longer
    // ones in a single-block allocation (SingleBlockStorage). See
    // detail/string_state.hpp for the storage model contract.
    //
    // An inline string's view points into the owning object, so moving
    // or destroying the object invalidates it, as with std::string's
    // small-string buffer. The characters are read through the state's
    // bytes, which relies on the compiler not doing type-based alias
    // analysis; MSVC doesn't.
    class SsoStorage
    {
    public:
        // Copies the characters. (nullptr, 0) gives an empty string.
        // May throw std::bad_alloc, only for strings that don't fit inline.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] static emex_string Create(
            const Char* data,
            std::size_t size)
        {
            assert(data != nullptr || size == 0);

            if (size > detail::InlineCapacity<Char>)
            {
                return SingleBlockStorage::Create<Char>(data, size);
            }

            const std::size_t bytes = size * sizeof(Char);
            const detail::InlineWords words =
                detail::PackInlineBytes(data, bytes);

            // Zero-initialized, so the bytes after the characters are the
            // terminator.
            emex_string state{};
            std::memcpy(&state, &words, detail::InlineBytes);

            state.metadata = StringMetadata{}
                .WithEncoding(detail::StringEncodingFor<Char>)
                .WithOwnership(StringOwnership::Borrowed)
                .WithNullTerminated(true)
                .Value()
                | detail::InlineBit
                | (static_cast<std::uint64_t>(bytes)
                    << detail::InlineLengthShift);

            return state;
        }

        // state must be the owning object's own member: an inline view
        // points into it. A borrowed or absent state comes back as it is.
        [[nodiscard]] static emex_string View(
            const emex_string& state) noexcept
        {
            emex_string view = state;

            if (detail::IsInline(state))
            {
                view.data = &state;
                view.length = static_cast<std::size_t>(
                    state.metadata >> detail::InlineLengthShift);
            }

            view.metadata &= ~(detail::PrivateBits | detail::InlineLengthMask);

            return view;
        }

        // Inline or in shared storage.
        [[nodiscard]] static bool IsOwned(
            const emex_string& state) noexcept
        {
            return (state.metadata & detail::PrivateBits) != 0;
        }

        // Only the single-block states are shared. Inline strings are
        // plain bit copies.
        [[nodiscard]] static bool IsShared(
            const emex_string& state) noexcept
        {
            return detail::IsStorageToken(state);
        }

        static void Retain(const emex_string& state) noexcept
        {
            SingleBlockStorage::Retain(state);
        }

        static void Release(const emex_string& state) noexcept
        {
            SingleBlockStorage::Release(state);
        }
    };
}
