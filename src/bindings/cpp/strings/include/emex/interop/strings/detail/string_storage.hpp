#pragma once

#include <emex/interop/strings/detail/encoding_traits.hpp>

#include <atomic>
#include <cstddef>
#include <string>
#include <utility>

namespace emex::interop::detail
{
    struct StringStorage;

    struct StringStorageOperations
    {
        emex_string (*view)(const StringStorage*) noexcept;
        void (*destroy)(StringStorage*) noexcept;
    };

    struct StringStorage
    {
        explicit StringStorage(
            const StringStorageOperations* operations) noexcept
            : operations_(operations)
        {
        }

        StringStorage(const StringStorage&) = delete;
        StringStorage& operator=(const StringStorage&) = delete;

        [[nodiscard]] emex_string View() const noexcept
        {
            return operations_->view(this);
        }

        void AddReference() noexcept
        {
            reference_count_.fetch_add(1, std::memory_order_relaxed);
        }

        void ReleaseReference() noexcept
        {
            if (reference_count_.fetch_sub(1, std::memory_order_acq_rel) == 1)
            {
                operations_->destroy(this);
            }
        }

    private:
        std::atomic<std::size_t> reference_count_{1};
        const StringStorageOperations* operations_;
    };

    template<typename String>
    class StringStorageModel final : public StringStorage
    {
    public:
        explicit StringStorageModel(String value)
            : StringStorage(&operations_), value_(std::move(value))
        {
        }

    private:
        using Char = typename String::value_type;

        [[nodiscard]] static emex_string GetView(
            const StringStorage* storage) noexcept
        {
            const auto* model = static_cast<const StringStorageModel*>(storage);
            return MakeStringView<Char>(model->value_.data(), model->value_.size());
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

    template<SupportedStringUnit Char, typename Traits, typename Allocator>
    [[nodiscard]] StringStorage* MakeStringStorage(
        std::basic_string<Char, Traits, Allocator> value)
    {
        using String = std::basic_string<Char, Traits, Allocator>;
        return new StringStorageModel<String>{std::move(value)};
    }

    [[nodiscard]] inline emex_string MakeStorageToken(
        StringStorage* storage) noexcept
    {
        emex_string token{};
        token.data = reinterpret_cast<decltype(token.data)>(storage);
        token.length = 0;
        token.encoding = NativeStringStorageEncoding;
        return token;
    }

    [[nodiscard]] inline bool IsStorageToken(const emex_string& value) noexcept
    {
        return value.data != nullptr &&
            value.encoding == NativeStringStorageEncoding;
    }

    [[nodiscard]] inline StringStorage* GetStorage(
        const emex_string& token) noexcept
    {
        const auto* pointer = static_cast<const void*>(token.data);
        return const_cast<StringStorage*>(
            static_cast<const StringStorage*>(pointer));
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
}
