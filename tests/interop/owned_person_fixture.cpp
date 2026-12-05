#include "native_contract_abi.h"

#include <emex/interop/strings/utf8_string.hpp>

#include <string>

namespace
{
    struct owned_person_storage
    {
        std::u8string name;
        std::u8string last_name;
        emex_test_owned_person abi;

        owned_person_storage()
            : name(u8"Grace \U0001F30D"),
              last_name(u8"Hopper"),
              abi{
                  emex::interop::BorrowUtf8String(name),
                  emex::interop::BorrowUtf8String(last_name)
              }
        {
        }
    };

    const owned_person_storage person{};
}

const void* emex_test_get_owned_person() noexcept
{
    return &person.abi;
}
