#include "native_contract_abi.h"
#include "native_contract_helpers.hpp"

#include <string_view>

namespace
{
    constexpr char8_t name[] = u8"Zo\u00EB\0River";
    constexpr char8_t last_name[] = u8"\u5C71\u7530";
    constexpr char8_t empty[] = u8"";
    constexpr char8_t supplementary[] = u8"\U0001F30D";
    constexpr char8_t combining[] = u8"e\u0301";
    constexpr char invalid_utf8[] = { static_cast<char>(0xC3), '(' };

    const emex_test_person person = emex::test::MakeAbi<emex_test_person>(
        std::u8string_view{ name, sizeof(name) / sizeof(char8_t) - 1 },
        std::u8string_view{ last_name, sizeof(last_name) / sizeof(char8_t) - 1 },
        std::u8string_view{ empty, 0 },
        emex_utf8_string{ nullptr, 0 },
        std::u8string_view{ supplementary, sizeof(supplementary) / sizeof(char8_t) - 1 },
        std::u8string_view{ combining, sizeof(combining) / sizeof(char8_t) - 1 },
        std::string_view{ invalid_utf8, sizeof(invalid_utf8) });
}

const void* emex_test_get_person() noexcept
{
    return &person;
}
