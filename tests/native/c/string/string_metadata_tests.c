#include <stdint.h>
#include <unity.h>
#include <emex/interop/string.h>

void TestStringMetadataZero(void)
{
    const emex_string value = { .data = NULL, .length = 0, .metadata = 0 };

    TEST_ASSERT_EQUAL_UINT64(0, value.metadata);
}

void TestStringMetadataStoresValue(void)
{
    const uint64_t metadata = UINT64_C(0x123456789ABCDEF0);
    const emex_string value = { .data = NULL, .length = 0, .metadata = metadata };

    TEST_ASSERT_EQUAL_UINT64(metadata, value.metadata);
}

void TestStringMetadataPreservedOnCopy(void)
{
    const uint64_t metadata = UINT64_C(0x123456789ABCDEF0);
    const emex_string original = { .data = NULL, .length = 0, .metadata = metadata };
    const emex_string copy = original;

    TEST_ASSERT_EQUAL_UINT64(original.metadata, copy.metadata);
}

void TestStringMetadataStoresUnknownBits(void)
{
    const emex_string value = { .data = NULL, .length = 0, .metadata = UINT64_MAX };

    TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, value.metadata);
}

void TestStringMetadataStoresHighAndLowBits(void)
{
    const emex_string high_bit = { .data = NULL, .length = 0, .metadata = UINT64_C(1) << 63 };
    const emex_string low_bit = { .data = NULL, .length = 0, .metadata = UINT64_C(1) };

    TEST_ASSERT_EQUAL_UINT64(UINT64_C(1) << 63, high_bit.metadata);
    TEST_ASSERT_EQUAL_UINT64(UINT64_C(1), low_bit.metadata);
}
