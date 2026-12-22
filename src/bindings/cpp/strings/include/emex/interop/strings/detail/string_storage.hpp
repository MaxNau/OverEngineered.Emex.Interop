#pragma once

#include <emex/interop/string.h>
#include <emex/interop/strings/detail/encoding_traits.hpp>
#include <emex/interop/strings/detail/string_metadata.hpp>

#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

namespace emex::interop::detail
{
    // NativeString's private marker for "data is a StringStorage*".
    // It is a reserved metadata bit, so a token is never a valid
    // emex_string and must never cross the ABI.
    inline constexpr std::uint64_t StorageTokenBit = UINT64_C(1) << 11;

    static_assert((StorageTokenBit& EMEX_STRING_RESERVED_MASK) == StorageTokenBit,
        "The storage token bit must be a reserved metadata bit.");

    // Added: private marker for "the characters are inside the state".
    // Same rules as StorageTokenBit. Used by the inline (SSO) model.
    inline constexpr std::uint64_t InlineBit = UINT64_C(1) << 12;

    // Added: every private marker a state can carry.
    inline constexpr std::uint64_t PrivateBits = StorageTokenBit | InlineBit;

    static_assert((PrivateBits& EMEX_STRING_RESERVED_MASK) == PrivateBits,
        "The private state bits must be reserved metadata bits.");

    static_assert((StorageTokenBit& InlineBit) == 0,
        "The private state bits must be distinct.");

    class StringStorage;

    struct StringStorageOperations
    {
        emex_string(*view)(const StringStorage*) noexcept;
        void (*destroy)(StringStorage*) noexcept;
    };

    // Reference-counted string storage, created with a count of 1.
    // Destroyed through its operations table, so it is always freed
    // by the module that allocated it.
    class StringStorage
    {
    public:
        StringStorage(const StringStorage&) = delete;
        StringStorage& operator=(const StringStorage&) = delete;

        [[nodiscard]] emex_string View() const noexcept
        {
            return operations_->view(this);
        }

        void AddReference() noexcept
        {
            [[maybe_unused]] const std::size_t previous =
                reference_count_.fetch_add(1, std::memory_order_relaxed);

            assert(previous != 0);
        }

        void ReleaseReference() noexcept
        {
            const std::size_t previous =
                reference_count_.fetch_sub(1, std::memory_order_acq_rel);

            assert(previous != 0);

            if (previous == 1)
            {
                operations_->destroy(this);
            }
        }

    protected:
        explicit StringStorage(
            const StringStorageOperations* operations) noexcept
            : operations_(operations)
        {
        }

        // Not virtual: destruction goes through operations_->destroy.
        ~StringStorage() = default;

    private:
        std::atomic<std::size_t> reference_count_{ 1 };
        const StringStorageOperations* operations_;
    };

    template<typename String>
    class StringStorageModel final : public StringStorage
    {
    public:
        explicit StringStorageModel(String value)
            : StringStorage(&operations_),
            value_(std::move(value))
        {
        }

    private:
        using Char = typename String::value_type;

        // The view is borrowed from whoever holds a reference.
        // basic_string::data() is never null and always null-terminated.
        [[nodiscard]] static emex_string GetView(
            const StringStorage* storage) noexcept
        {
            const auto* model =
                static_cast<const StringStorageModel*>(storage);

            return MakeStringView<Char>(
                model->value_.data(),
                model->value_.size(),
                true);
        }

        static void Destroy(StringStorage* storage) noexcept
        {
            delete static_cast<StringStorageModel*>(storage);
        }

        inline static constexpr StringStorageOperations operations_{
            &GetView,
            &Destroy
        };

        String value_;
    };

    // Returns storage with a reference count of 1.
    template<SupportedStringUnit Char, typename Traits, typename Allocator>
    [[nodiscard]] StringStorage* MakeStringStorage(
        std::basic_string<Char, Traits, Allocator> value)
    {
        using String = std::basic_string<Char, Traits, Allocator>;

        return new StringStorageModel<String>{ std::move(value) };
    }

    [[nodiscard]] inline emex_string MakeStorageToken(
        StringStorage* storage) noexcept
    {
        assert(storage != nullptr);

        emex_string token{};
        token.data = storage;
        token.metadata = StorageTokenBit;

        return token;
    }

    [[nodiscard]] inline bool IsStorageToken(
        const emex_string& value) noexcept
    {
        return value.data != nullptr &&
            (value.metadata & StorageTokenBit) != 0;
    }

    // Added: the state holds its characters itself.
    [[nodiscard]] inline bool IsInline(
        const emex_string& value) noexcept
    {
        return (value.metadata & InlineBit) != 0;
    }

    [[nodiscard]] inline StringStorage* GetStorage(
        const emex_string& token) noexcept
    {
        assert(IsStorageToken(token));

        return static_cast<StringStorage*>(
            const_cast<void*>(token.data));
    }

    inline void AddReference(StringStorage* storage) noexcept
    {
        if (storage != nullptr)
        {
            storage->AddReference();
        }
    }

    inline void ReleaseReference(StringStorage* storage) noexcept
    {
        if (storage != nullptr)
        {
            storage->ReleaseReference();
        }
    }

    // Atomic reference count for the single-block and inline
    // models, created with a count of 1.
    class StringRefCount
    {
    public:
        StringRefCount() noexcept = default;

        StringRefCount(const StringRefCount&) = delete;
        StringRefCount& operator=(const StringRefCount&) = delete;

        void Retain() noexcept
        {
            [[maybe_unused]] const std::size_t previous =
                count_.fetch_add(1, std::memory_order_relaxed);

            assert(previous != 0);
        }

        // Drops one reference. Returns true when it was the last one,
        // and the caller must destroy the string.
        [[nodiscard]] bool Release() noexcept
        {
            // Only a reference holder can add a reference, so when this
            // is the only one nobody can race the destruction, and the
            // atomic read-modify-write is skipped. The acquire load
            // pairs with the release of the previous holders.
            if (count_.load(std::memory_order_acquire) == 1)
            {
                return true;
            }

            const std::size_t previous =
                count_.fetch_sub(1, std::memory_order_acq_rel);

            assert(previous != 0);

            return previous == 1;
        }

    private:
        std::atomic<std::size_t> count_{ 1 };
    };

    static_assert(sizeof(StringRefCount) == sizeof(std::size_t));
}
