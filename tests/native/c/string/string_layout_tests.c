#include <stddef.h>
#include <stdint.h>
#include <unity.h>
#include <emex/interop/string.h>

_Static_assert(offsetof(emex_string, data) == 0, "data must be the first field");
_Static_assert(offsetof(emex_string, length) == sizeof(const void*), "length must follow data");
_Static_assert(offsetof(emex_string, metadata) == sizeof(const void*) + sizeof(size_t), "metadata must follow length");
_Static_assert(sizeof(emex_string) == sizeof(const void*) + sizeof(size_t) + sizeof(uint64_t), "unexpected emex_string size");
_Static_assert(_Alignof(emex_string) >= _Alignof(const void*), "emex_string alignment must support pointers");
_Static_assert(_Alignof(emex_string) >= _Alignof(size_t), "emex_string alignment must support size_t");
_Static_assert(_Alignof(emex_string) >= _Alignof(uint64_t), "emex_string alignment must support metadata");

void TestStringLayout(void)
{
    const size_t expected_size = sizeof(const void*) + sizeof(size_t) + sizeof(uint64_t);

    TEST_ASSERT_EQUAL_size_t(expected_size, sizeof(emex_string));
    TEST_ASSERT_EQUAL_size_t(_Alignof(uint64_t), _Alignof(emex_string));
    TEST_ASSERT_EQUAL_size_t(sizeof(uint64_t), sizeof(((emex_string*)0)->metadata));
    TEST_ASSERT_EQUAL_size_t(sizeof(emex_string), offsetof(emex_string, metadata) + sizeof(uint64_t));
}
