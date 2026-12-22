#include <benchmark/benchmark.h>

#include <emex/interop/strings/string.hpp>
#include <emex/interop/strings/borrowed_native_string.hpp>
#include <emex/interop/strings/owned_native_string.hpp>
#include <emex/interop/strings/native_string.hpp>
#include <emex/interop/strings/detail/string_state.hpp>

#include <cstddef>
#include <cstdlib>
#include <new>
#include <string>
#include <string_view>
#include <utility>
#include <array>
#include <cstdint>
using namespace emex::interop;

// ============================================================
// Allocation counting
//
// Counts calls to the global operator new on the benchmark thread, and
// the bytes requested, so allocations and memory can be read next to
// time. Heap bookkeeping overhead and peak usage are not measured.
// ============================================================

namespace
{
    struct AllocationCounters
    {
        std::size_t calls = 0;
        std::size_t bytes = 0;
    };

    AllocationCounters& Counters() noexcept
    {
        thread_local AllocationCounters counters;

        return counters;
    }

    class AllocationMeter
    {
    public:
        AllocationMeter() noexcept
            : start_(Counters())
        {
        }

        // Reports allocations and requested bytes per iteration. Call
        // after the loop.
        void Report(benchmark::State& state) const
        {
            // A copy, because setting a counter may allocate.
            const AllocationCounters now = Counters();

            state.counters["allocs"] = benchmark::Counter(
                static_cast<double>(now.calls - start_.calls),
                benchmark::Counter::kAvgIterations);

            state.counters["bytes"] = benchmark::Counter(
                static_cast<double>(now.bytes - start_.bytes),
                benchmark::Counter::kAvgIterations);
        }

    private:
        AllocationCounters start_;
    };
}

void* operator new(std::size_t size)
{
    AllocationCounters& counters = Counters();

    ++counters.calls;
    counters.bytes += size;

    if (void* block = std::malloc(size != 0 ? size : 1))
    {
        return block;
    }

    throw std::bad_alloc{};
}

void operator delete(void* block) noexcept
{
    std::free(block);
}

void operator delete(void* block, std::size_t) noexcept
{
    std::free(block);
}

// ============================================================
// std::string
// ============================================================

static void BM_StdStringConstruction(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));

    AllocationMeter meter;

    for (auto _ : state)
    {
        std::string value(length, 'x');
        benchmark::DoNotOptimize(value);
    }

    meter.Report(state);
    state.counters["object_bytes"] = static_cast<double>(sizeof(std::string));
}

// Same pointer and length as BM_OwnedNativeStringConstructionFromChars.
static void BM_StdStringConstructionFromChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    const char* data = source.data();

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(data);

        std::string value(data, length);
        benchmark::DoNotOptimize(value);
    }

    meter.Report(state);
    state.counters["object_bytes"] = static_cast<double>(sizeof(std::string));
}

static void BM_StdStringCopy(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    std::string source(length, 'x');

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(source);

        std::string value(source);
        benchmark::DoNotOptimize(value);
    }

    meter.Report(state);
}

// Two moves per iteration, no setup and no clock calls in the loop.
static void BM_StdStringMove(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));

    std::string a(length, 'x');
    std::string b;

    AllocationMeter meter;

    for (auto _ : state)
    {
        b = std::move(a);
        a = std::move(b);

        benchmark::DoNotOptimize(a);
        benchmark::DoNotOptimize(b);
    }

    meter.Report(state);
}

static void BM_StdStringAccess(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    std::string value(length, 'x');

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(value.data());
        benchmark::DoNotOptimize(value.size());
    }
}

// ============================================================
// emex_string free helpers
// ============================================================

static void BM_BorrowString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    std::string source(length, 'x');

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(source);

        const auto value = BorrowString(source);
        benchmark::DoNotOptimize(value);
    }
}

static void BM_HelperLength(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(Length(value));
    }
}

static void BM_HelperMetadata(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(Metadata(value));
        benchmark::DoNotOptimize(Encoding(value));
        benchmark::DoNotOptimize(Ownership(value));
    }
}

static void BM_HelperValidation(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(IsValid(value));
        benchmark::DoNotOptimize(IsValid<char>(value));
    }
}

static void BM_HelperAsSpan(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(AsSpan(value));
    }
}

static void BM_HelperAsChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(AsChars<char>(value));
    }
}

static void BM_HelperGetString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        auto result = GetString<char>(value);
        benchmark::DoNotOptimize(result);
    }

    meter.Report(state);
}

static void BM_HelperToString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    auto value = BorrowString(source);

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        auto result = ToString<char>(value);
        benchmark::DoNotOptimize(result);
    }

    meter.Report(state);
}

// ============================================================
// BorrowedNativeString
// ============================================================

static void BM_BorrowedNativeStringConstruction(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    std::string source(length, 'x');

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(source);

        BorrowedNativeString value(source);
        benchmark::DoNotOptimize(value);
    }
}

static void BM_BorrowedNativeStringCopy(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString original(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(original);

        BorrowedNativeString copy(original);
        benchmark::DoNotOptimize(copy);
    }
}

// ============================================================
// NativeString (borrowed)
// ============================================================

static void BM_NativeStringConstruction(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(borrowed);

        NativeString value(borrowed);
        benchmark::DoNotOptimize(value);
    }
}

static void BM_NativeStringCopy(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString original(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(original);

        NativeString copy(original);
        benchmark::DoNotOptimize(copy);
    }
}

// Two moves per iteration, no setup and no clock calls in the loop.
static void BM_NativeStringMove(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);

    NativeString a(borrowed);
    NativeString b;

    for (auto _ : state)
    {
        b = std::move(a);
        a = std::move(b);

        benchmark::DoNotOptimize(a);
        benchmark::DoNotOptimize(b);
    }
}

static void BM_NativeStringAccess(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        const emex_string view = value.View();
        benchmark::DoNotOptimize(view.data);
        benchmark::DoNotOptimize(view.length);
    }
}

static void BM_NativeStringMetadata(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(value.Metadata());
        benchmark::DoNotOptimize(value.Encoding());
        benchmark::DoNotOptimize(value.Ownership());
        benchmark::DoNotOptimize(value.IsNullTerminated());
    }
}

static void BM_NativeStringValidation(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(value.IsValid());
        benchmark::DoNotOptimize(value.IsValid<char>());
    }
}

static void BM_NativeStringAsSpan(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(value.AsSpan());
    }
}

static void BM_NativeStringAsChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);
        benchmark::DoNotOptimize(value.AsChars<char>());
    }
}

static void BM_NativeStringGetString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        auto result = value.GetString<char>();
        benchmark::DoNotOptimize(result);
    }

    meter.Report(state);
}

static void BM_NativeStringToString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    BorrowedNativeString borrowed(source);
    NativeString value(borrowed);

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        auto result = value.ToString<char>();
        benchmark::DoNotOptimize(result);
    }

    meter.Report(state);
}

// ============================================================
// OwnedNativeString
// ============================================================

// End-to-end: the input std::string is created inside the loop, so its
// allocation is part of the time. Compare with BM_StdStringConstruction.
static void BM_OwnedNativeStringConstruction(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string input(length, 'x');

    AllocationMeter meter;

    for (auto _ : state)
    {
        OwnedNativeString value{ input };
        benchmark::DoNotOptimize(value);
    }

    meter.Report(state);
    state.counters["object_bytes"] =
        static_cast<double>(sizeof(OwnedNativeString));
}

// Like-for-like: an owned copy of the characters from a pointer and a
// length, with no temporary std::string. Compare with
// BM_StdStringConstructionFromChars.
static void BM_OwnedNativeStringConstructionFromChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string source(length, 'x');
    const char* data = source.data();

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(data);

        auto owned = emex::interop::detail::StringState::Own<char>(
            data,
            length);
        benchmark::DoNotOptimize(owned);
    }

    meter.Report(state);
    state.counters["object_bytes"] =
        static_cast<double>(sizeof(OwnedNativeString));
}

// This measures NativeString copying of an owned string, not copying
// OwnedNativeString (which is move-only).
static void BM_OwnedNativeStringCopy(benchmark::State& state)
{
    OwnedNativeString owned{
        std::string(static_cast<std::size_t>(state.range(0)), 'x')
    };
    NativeString source{ std::move(owned) };

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(source);

        NativeString value{ source };
        benchmark::DoNotOptimize(value);
    }

    meter.Report(state);
}

// Two ownership moves per iteration, no setup and no clock calls in
// the loop.
static void BM_OwnedNativeStringMove(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));

    OwnedNativeString a{ std::string(length, 'x') };
    OwnedNativeString b;

    AllocationMeter meter;

    for (auto _ : state)
    {
        b = std::move(a);
        a = std::move(b);

        benchmark::DoNotOptimize(a);
        benchmark::DoNotOptimize(b);
    }

    meter.Report(state);
}

static void BM_StdStringMoveAssignNonEmpty(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));

    std::string a(length, 'a');
    std::string b(length, 'b');

    AllocationMeter meter;

    for (auto _ : state)
    {
        b = std::move(a);
        a = std::move(b);

        benchmark::DoNotOptimize(a);
        benchmark::DoNotOptimize(b);
    }

    meter.Report(state);
}

static void BM_OwnedNativeStringMoveAssignNonEmpty(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));

    OwnedNativeString a{ std::string(length, 'a') };
    OwnedNativeString b{ std::string(length, 'b') };

    AllocationMeter meter;

    for (auto _ : state)
    {
        b = std::move(a);
        a = std::move(b);

        benchmark::DoNotOptimize(a);
        benchmark::DoNotOptimize(b);
    }

    meter.Report(state);
}

static void BM_StdStringMoveAssignReleaseFromChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string dSource(length, 'd');
    const std::string sSource(length, 's');
    const char* d = dSource.data();
    const char* s = sSource.data();

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(d);
        benchmark::DoNotOptimize(s);

        std::string destination(d, length);
        std::string source(s, length);

        destination = std::move(source);

        benchmark::DoNotOptimize(destination);
    }

    meter.Report(state);
}

static void BM_OwnedNativeStringMoveAssignReleaseFromChars(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string dSource(length, 'd');
    const std::string sSource(length, 's');
    const char* d = dSource.data();
    const char* s = sSource.data();

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(d);
        benchmark::DoNotOptimize(s);

        OwnedNativeString destination{ std::string_view{ d, length } };
        OwnedNativeString source{ std::string_view{ s, length } };

        destination = std::move(source);

        benchmark::DoNotOptimize(destination);
    }

    meter.Report(state);
}

static void BM_StdStringMoveAssignReleaseFromString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string destinationSource(length, 'd');
    const std::string sourceSource(length, 's');

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(destinationSource);
        benchmark::DoNotOptimize(sourceSource);

        std::string destination(destinationSource);
        std::string source(sourceSource);

        destination = std::move(source);

        benchmark::DoNotOptimize(destination);
    }

    meter.Report(state);
}

static void BM_OwnedNativeStringMoveAssignReleaseFromString(benchmark::State& state)
{
    const auto length = static_cast<std::size_t>(state.range(0));
    const std::string destinationSource(length, 'd');
    const std::string sourceSource(length, 's');

    AllocationMeter meter;

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(destinationSource);
        benchmark::DoNotOptimize(sourceSource);

        OwnedNativeString destination{ destinationSource };
        OwnedNativeString source{ sourceSource };

        destination = std::move(source);

        benchmark::DoNotOptimize(destination);
    }

    meter.Report(state);
}

static void BM_OwnedNativeStringAccess(benchmark::State& state)
{
    OwnedNativeString owned{
        std::string(static_cast<std::size_t>(state.range(0)), 'x')
    };
    NativeString value{ std::move(owned) };

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        const emex_string view = value.View();
        benchmark::DoNotOptimize(view.data);
        benchmark::DoNotOptimize(view.length);
    }
}

static void BM_OwnedNativeStringAsChars(benchmark::State& state)
{
    OwnedNativeString owned{
        std::string(static_cast<std::size_t>(state.range(0)), 'x')
    };
    NativeString value{ std::move(owned) };

    for (auto _ : state)
    {
        benchmark::DoNotOptimize(value);

        auto chars = value.AsChars<char>();
        benchmark::DoNotOptimize(chars);
    }
}


// ============================================================
// Typical request flow: 15 headers passed through a callback
// ============================================================

namespace
{
    constexpr std::size_t RequestHeaderCount = 15;

    struct RequestHeaderInput
    {
        const char* name;
        const char* value;
    };

    constexpr std::array<RequestHeaderInput, RequestHeaderCount>
        RequestHeaders{ {
            { "accept", "application/json" },
            { "content-type", "application/json; charset=utf-8" },
            { "authorization", "Bearer abcdef0123456789abcdef0123456789" },
            { "user-agent", "Emex/1.0" },
            { "host", "api.example.test" },
            { "accept-encoding", "gzip, deflate, br" },
            { "cache-control", "no-cache" },
            { "x-request-id", "req-0123456789abcdef" },
            { "x-client-version", "2026.12.08" },
            { "x-correlation-id", "corr-0123456789abcdef0123456789" },
            { "if-none-match", "\"a1b2c3d4e5f6\"" },
            { "origin", "https://app.example.test" },
            { "referer", "https://app.example.test/dashboard" },
            { "x-feature-flags", "feature-a,feature-b,feature-c" },
            { "x-trace-context", "trace-0123456789abcdef-span-0123456789" }
        } };

    struct StdRequestHeader
    {
        std::string name;
        std::string value;
    };

    struct NativeRequestHeader
    {
        NativeString name;
        NativeString value;
    };

    using StdRequest = std::array<
        StdRequestHeader, RequestHeaderCount>;

    using NativeRequest = std::array<
        NativeRequestHeader, RequestHeaderCount>;

    std::uint64_t HashRequestBytes(
        const char* data,
        std::size_t length) noexcept
    {
        std::uint64_t hash = 14695981039346656037ull;

        for (std::size_t i = 0; i < length; ++i)
        {
            hash ^= static_cast<unsigned char>(data[i]);
            hash *= 1099511628211ull;
        }

        return hash;
    }

    // Creates the input strings once, outside the timed benchmark.
    StdRequest MakeStdRequest()
    {
        return StdRequest{ {
            { "accept-header-name", "application/json; version=2026" },
            { "content-type-header", "application/json; charset=utf-8; version=2026" },
            { "authorization-key", "Bearer abcdef0123456789abcdef0123456789abcdef" },
            { "user-agent-header", "Emex/1.0; Windows x64; build=2026" },
            { "host-server-name", "api.example.test.internal" },
            { "accept-encoding-key", "gzip, deflate, br, zstd" },
            { "cache-control-key", "no-cache, no-store, must-revalidate" },
            { "x-request-identifier", "req-0123456789abcdef0123456789" },
            { "x-client-version-id", "2026.12.08-build.12345" },
            { "x-correlation-identifier", "corr-0123456789abcdef0123456789abcdef" },
            { "if-none-match-header", "\"a1b2c3d4e5f678901234567890abcdef\"" },
            { "origin-header-value", "https://app.example.test" },
            { "referer-header-value", "https://app.example.test/dashboard/home" },
            { "x-feature-flags-key", "feature-a,feature-b,feature-c,feature-d" },
            { "x-trace-context-key", "trace-0123456789abcdef-span-0123456789abcdef" }
        } };
    }

    // Constructs 30 fresh std::string objects from the same source.
    StdRequest MakeStdRequest(const StdRequest& source)
    {
        return StdRequest{ {
            { std::string{ source[0].name }, std::string{ source[0].value } },
            { std::string{ source[1].name }, std::string{ source[1].value } },
            { std::string{ source[2].name }, std::string{ source[2].value } },
            { std::string{ source[3].name }, std::string{ source[3].value } },
            { std::string{ source[4].name }, std::string{ source[4].value } },
            { std::string{ source[5].name }, std::string{ source[5].value } },
            { std::string{ source[6].name }, std::string{ source[6].value } },
            { std::string{ source[7].name }, std::string{ source[7].value } },
            { std::string{ source[8].name }, std::string{ source[8].value } },
            { std::string{ source[9].name }, std::string{ source[9].value } },
            { std::string{ source[10].name }, std::string{ source[10].value } },
            { std::string{ source[11].name }, std::string{ source[11].value } },
            { std::string{ source[12].name }, std::string{ source[12].value } },
            { std::string{ source[13].name }, std::string{ source[13].value } },
            { std::string{ source[14].name }, std::string{ source[14].value } }
        } };
    }

    // Constructs 30 fresh NativeString objects from the same std::string source.
    NativeRequest MakeNativeRequest(const StdRequest& source)
    {
        return NativeRequest{ {
            {
                NativeString{ OwnedNativeString{ source[0].name } },
                NativeString{ OwnedNativeString{ source[0].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[1].name } },
                NativeString{ OwnedNativeString{ source[1].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[2].name } },
                NativeString{ OwnedNativeString{ source[2].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[3].name } },
                NativeString{ OwnedNativeString{ source[3].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[4].name } },
                NativeString{ OwnedNativeString{ source[4].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[5].name } },
                NativeString{ OwnedNativeString{ source[5].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[6].name } },
                NativeString{ OwnedNativeString{ source[6].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[7].name } },
                NativeString{ OwnedNativeString{ source[7].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[8].name } },
                NativeString{ OwnedNativeString{ source[8].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[9].name } },
                NativeString{ OwnedNativeString{ source[9].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[10].name } },
                NativeString{ OwnedNativeString{ source[10].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[11].name } },
                NativeString{ OwnedNativeString{ source[11].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[12].name } },
                NativeString{ OwnedNativeString{ source[12].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[13].name } },
                NativeString{ OwnedNativeString{ source[13].value } }
            },
            {
                NativeString{ OwnedNativeString{ source[14].name } },
                NativeString{ OwnedNativeString{ source[14].value } }
            }
        } };
    }

    std::uint64_t ProcessStdRequest(const StdRequest& request)
    {
        std::uint64_t hash = 14695981039346656037ull;

        for (const auto& header : request)
        {
            hash ^= HashRequestBytes(
                header.name.data(), header.name.size());

            hash *= 1099511628211ull;

            hash ^= HashRequestBytes(
                header.value.data(), header.value.size());

            hash *= 1099511628211ull;
        }

        return hash;
    }

    std::uint64_t ProcessNativeRequest(const NativeRequest& request)
    {
        std::uint64_t hash = 14695981039346656037ull;

        for (const auto& header : request)
        {
            const auto name = header.name.AsChars<char>();
            const auto value = header.value.AsChars<char>();

            hash ^= HashRequestBytes(name.data(), name.size());
            hash *= 1099511628211ull;

            hash ^= HashRequestBytes(value.data(), value.size());
            hash *= 1099511628211ull;
        }

        return hash;
    }
}

static void BM_StdStringRequest15HeadersCallback(
    benchmark::State& state)
{
    const StdRequest source = MakeStdRequest();

    AllocationMeter meter;

    for (auto _ : state)
    {
        {
            StdRequest request = MakeStdRequest(source);

            const auto result = ProcessStdRequest(request);

            benchmark::DoNotOptimize(result);
            benchmark::ClobberMemory();
        } // All 30 std::string objects are destroyed here.
    }

    meter.Report(state);

    state.counters["headers"] =
        static_cast<double>(RequestHeaderCount);
}

static void BM_NativeStringRequest15HeadersCallback(
    benchmark::State& state)
{
    const StdRequest source = MakeStdRequest();

    AllocationMeter meter;

    for (auto _ : state)
    {
        NativeRequest request = MakeNativeRequest(source);

        const auto result = ProcessNativeRequest(request);

        benchmark::DoNotOptimize(result);
        benchmark::ClobberMemory();
    }

    meter.Report(state);

    state.counters["headers"] =
        static_cast<double>(RequestHeaderCount);
}
// ============================================================
// Registration
// ============================================================

#define REGISTER_STRING_BENCHMARK(name, group) \
    BENCHMARK(name)->Name(group "\\" #name)    \
        ->RangeMultiplier(2)                   \
        ->Range(1, 1 << 20)                    \
        ->Repetitions(3)                       \
        ->ReportAggregatesOnly(true)

// Construction
REGISTER_STRING_BENCHMARK(BM_StdStringConstruction, "Construction\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringConstruction, "Construction\\Owned");

REGISTER_STRING_BENCHMARK(BM_StdStringConstruction, "Construction\\Borrowed");
REGISTER_STRING_BENCHMARK(BM_BorrowedNativeStringConstruction, "Construction\\Borrowed");

REGISTER_STRING_BENCHMARK(BM_NativeStringConstruction, "Construction\\Native");

// Construction from chars
REGISTER_STRING_BENCHMARK(BM_StdStringConstructionFromChars, "ConstructionFromChars\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringConstructionFromChars, "ConstructionFromChars\\Owned");

// Copy
REGISTER_STRING_BENCHMARK(BM_StdStringCopy, "Copy\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringCopy, "Copy\\Owned");

REGISTER_STRING_BENCHMARK(BM_StdStringCopy, "Copy\\Borrowed");
REGISTER_STRING_BENCHMARK(BM_BorrowedNativeStringCopy, "Copy\\Borrowed");

REGISTER_STRING_BENCHMARK(BM_StdStringCopy, "Copy\\Native");
REGISTER_STRING_BENCHMARK(BM_NativeStringCopy, "Copy\\Native");

// Move
REGISTER_STRING_BENCHMARK(BM_StdStringMove, "Move\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringMove, "Move\\Owned");

REGISTER_STRING_BENCHMARK(BM_StdStringMove, "Move\\Native");
REGISTER_STRING_BENCHMARK(BM_NativeStringMove, "Move\\Native");

// Move assignment: non-empty destination
REGISTER_STRING_BENCHMARK(BM_StdStringMoveAssignNonEmpty, "MoveAssignNonEmpty\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringMoveAssignNonEmpty, "MoveAssignNonEmpty\\Owned");

// Move assignment: release from chars
REGISTER_STRING_BENCHMARK(BM_StdStringMoveAssignReleaseFromChars, "MoveAssignReleaseFromChars\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringMoveAssignReleaseFromChars, "MoveAssignReleaseFromChars\\Owned");

// Move assignment: release from string
REGISTER_STRING_BENCHMARK(BM_StdStringMoveAssignReleaseFromString, "MoveAssignReleaseFromString\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringMoveAssignReleaseFromString, "MoveAssignReleaseFromString\\Owned");

// Access
REGISTER_STRING_BENCHMARK(BM_StdStringAccess, "Access\\Owned");
REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringAccess, "Access\\Owned");

REGISTER_STRING_BENCHMARK(BM_StdStringAccess, "Access\\Native");
REGISTER_STRING_BENCHMARK(BM_NativeStringAccess, "Access\\Native");

// SDK-specific benchmarks: retain these; they do not need std::string counterparts.
REGISTER_STRING_BENCHMARK(BM_BorrowString, "Helpers\\BorrowString");
REGISTER_STRING_BENCHMARK(BM_HelperLength, "Helpers\\Length");
REGISTER_STRING_BENCHMARK(BM_HelperMetadata, "Helpers\\Metadata");
REGISTER_STRING_BENCHMARK(BM_HelperValidation, "Helpers\\Validation");
REGISTER_STRING_BENCHMARK(BM_HelperAsSpan, "Helpers\\AsSpan");
REGISTER_STRING_BENCHMARK(BM_HelperAsChars, "Helpers\\AsChars");
REGISTER_STRING_BENCHMARK(BM_HelperGetString, "Helpers\\GetString");
REGISTER_STRING_BENCHMARK(BM_HelperToString, "Helpers\\ToString");

REGISTER_STRING_BENCHMARK(BM_NativeStringMetadata, "NativeString\\Metadata");
REGISTER_STRING_BENCHMARK(BM_NativeStringValidation, "NativeString\\Validation");
REGISTER_STRING_BENCHMARK(BM_NativeStringAsSpan, "NativeString\\AsSpan");
REGISTER_STRING_BENCHMARK(BM_NativeStringAsChars, "NativeString\\AsChars");
REGISTER_STRING_BENCHMARK(BM_NativeStringGetString, "NativeString\\GetString");
REGISTER_STRING_BENCHMARK(BM_NativeStringToString, "NativeString\\ToString");

REGISTER_STRING_BENCHMARK(BM_OwnedNativeStringAsChars, "OwnedNativeString\\AsChars");

// Integration
REGISTER_STRING_BENCHMARK(BM_StdStringRequest15HeadersCallback, "Integration\\Request15HeadersCallback");
REGISTER_STRING_BENCHMARK(BM_NativeStringRequest15HeadersCallback, "Integration\\Request15HeadersCallback");
