#include "native_contract_abi.h"

const void* emex_test_get_person() noexcept;
const void* emex_test_get_owned_person() noexcept;

extern "C" EMEX_TEST_FIXTURES_API const void* EMEX_TEST_FIXTURES_CALL
emex_test_get_contract(emex_test_contract_id id)
{
    switch (id)
    {
    case EMEX_TEST_PERSON:
        return emex_test_get_person();
    case EMEX_TEST_OWNED_PERSON:
        return emex_test_get_owned_person();
    default:
        return nullptr;
    }
}
