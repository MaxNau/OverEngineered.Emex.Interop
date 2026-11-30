#pragma once

#include <emex/interop/string.h>

#include <stdint.h>

#if defined(_WIN32)
#if defined(EMEX_TEST_FIXTURES_EXPORTS)
#define EMEX_TEST_FIXTURES_API __declspec(dllexport)
#else
#define EMEX_TEST_FIXTURES_API __declspec(dllimport)
#endif
#define EMEX_TEST_FIXTURES_CALL __cdecl
#else
#define EMEX_TEST_FIXTURES_API __attribute__((visibility("default")))
#define EMEX_TEST_FIXTURES_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum emex_test_contract_id {
    EMEX_TEST_PERSON = 1,
    EMEX_TEST_OWNED_PERSON = 2
} emex_test_contract_id;

typedef struct emex_test_person {
    emex_utf8_string name;
    emex_utf8_string last_name;
    emex_utf8_string empty;
    emex_utf8_string absent;
    emex_utf8_string supplementary;
    emex_utf8_string combining;
    emex_utf8_string invalid_utf8;
} emex_test_person;

typedef struct emex_test_owned_person {
    emex_utf8_string name;
    emex_utf8_string last_name;
} emex_test_owned_person;

EMEX_TEST_FIXTURES_API const void* EMEX_TEST_FIXTURES_CALL
emex_test_get_contract(emex_test_contract_id id);

#ifdef __cplusplus
}
#endif
