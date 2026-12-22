#pragma once

#include <emex/interop/strings/config.hpp>

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_storage.hpp>

#include <cassert>
#include <cstddef>
#include <limits>
#include <new>
#include <string>
#include <type_traits>

namespace emex::interop::detail
{
    // The header of a single-block string and how the block is released,
    // chosen by StringBlockHeap in config.hpp. The characters, then a
    // terminator, follow the header in the same allocation.
    static_assert(
        std::is_same_v<StringBlockHeap, SharedHeapBlocks> ||
        std::is_same_v<StringBlockHeap, ModuleSafeBlocks>,
        "StringBlockHeap must be SharedHeapBlocks or ModuleSafeBlocks.");

    template<typename Policy>
    struct SingleBlockLayout;

    // The block is freed with ::operator delete by whichever module drops
    // the last reference. Every module must use the same heap.
    template<>
    struct SingleBlockLayout<SharedHeapBlocks>
    {
        struct Header
        {
            StringRefCount refs;
        };

        static void Construct(void* block) noexcept
        {
            ::new (block) Header();
        }

        static void Release(Header* header) noexcept
        {
            if (header->refs.Release())
            {
               ::operator delete(header);
            }
        }
    };

    // Every block records the function that frees it, so a module other
    // than the allocating one can release it.
    template<>
    struct SingleBlockLayout<ModuleSafeBlocks>
    {
        struct Header
        {
            explicit Header(void (*destroyFunction)(Header*) noexcept) noexcept
                : destroy(destroyFunction)
            {
            }

            StringRefCount refs;
            void (*destroy)(Header*) noexcept;
        };

        static void Construct(void* block) noexcept
        {
            ::new (block) Header(&Destroy);
        }

        static void Release(Header* header) noexcept
        {
            if (!header->refs.Release())
            {
                return;
            }

            // A block allocated by this module skips the indirect call.
            if (header->destroy == &Destroy)
            {
                Destroy(header);
            }
            else
            {
                header->destroy(header);
            }
        }

    private:
        static void Destroy(Header* header) noexcept
        {
            header->~Header();
            ::operator delete(header);
        }
    };

    using ActiveSingleBlockLayout = SingleBlockLayout<StringBlockHeap>;
    using SingleBlockHeader = ActiveSingleBlockLayout::Header;

    static_assert(std::is_trivially_destructible_v<SingleBlockHeader>,
        "Freeing a block must not need to run a header destructor.");

    static_assert(sizeof(SingleBlockHeader) % alignof(char32_t) == 0,
        "The characters after the header must be aligned for every unit type.");

    static_assert(alignof(SingleBlockHeader) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__,
        "operator new must be enough to align the header.");
}

namespace emex::interop
{
    // Storage model: the characters live in one reference-counted
    // allocation, right after a header. The state is
    // { chars pointer, byte length, metadata | StorageTokenBit }, so
    // View() reads nothing from the block and calls nothing: it only
    // clears the private bit. See detail/string_state.hpp for the
    // storage model contract, and config.hpp for how blocks are freed.
    //
    // There is no adopting overload of Create: the characters are always
    // copied into the block.
    class SingleBlockStorage
    {
    public:
        // Copies the characters. (nullptr, 0) gives an empty string,
        // which still allocates. May throw std::bad_alloc.
        template<detail::SupportedStringUnit Char>
        [[nodiscard]] static emex_string Create(
            const Char* data,
            std::size_t size)
        {
            assert(data != nullptr || size == 0);

            constexpr std::size_t headerSize =
                sizeof(detail::SingleBlockHeader);

            constexpr std::size_t maxUnits =
                (std::numeric_limits<std::size_t>::max() - headerSize) /
                sizeof(Char);

            if (size >= maxUnits)
            {
                throw std::bad_alloc{};
            }

            void* block = ::operator new(headerSize + (size + 1) * sizeof(Char));

            detail::ActiveSingleBlockLayout::Construct(block);

            Char* chars = reinterpret_cast<Char*>(
                static_cast<std::byte*>(block) + headerSize);

            if (size != 0)
            {
                std::char_traits<Char>::copy(chars, data, size);
            }

            chars[size] = Char{};

            emex_string state = detail::MakeStringView<Char>(chars, size, true);
            state.metadata |= detail::StorageTokenBit;

            return state;
        }

        // A borrowed or absent state carries no private bit, so it comes
        // back as it is.
        [[nodiscard]] static emex_string View(
            const emex_string& state) noexcept
        {
            emex_string view = state;
            view.metadata &= ~detail::StorageTokenBit;

            return view;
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
            HeaderOf(state)->refs.Retain();
        }

        static void Release(const emex_string& state) noexcept
        {
            detail::ActiveSingleBlockLayout::Release(HeaderOf(state));
        }

    private:
        [[nodiscard]] static detail::SingleBlockHeader* HeaderOf(
            const emex_string& state) noexcept
        {
            assert(detail::IsStorageToken(state));

            auto* chars = static_cast<std::byte*>(const_cast<void*>(state.data));

            return reinterpret_cast<detail::SingleBlockHeader*>(
                chars - sizeof(detail::SingleBlockHeader));
        }
    };
}
