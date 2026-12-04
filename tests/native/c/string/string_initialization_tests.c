#include <unity.h>
#include <emex/interop/string.h>

void TestStringZeroInitialization(void)
{
    const emex_string value = { 0 };

    TEST_ASSERT_NULL(value.data);
    TEST_ASSERT_EQUAL_size_t(0, value.length);
    TEST_ASSERT_EQUAL_UINT64(0, value.metadata);
}

void TestStringAbsentInitialization(void)
{
    const emex_string value = { .data = NULL, .length = 0, .metadata = 0 };

    TEST_ASSERT_NULL(value.data);
    TEST_ASSERT_EQUAL_size_t(0, value.length);
    TEST_ASSERT_EQUAL_UINT64(0, value.metadata);
}

void TestStringEmptyPresentInitialization(void)
{
    const char text[] = "";
    const emex_string value = { .data = text, .length = 0, .metadata = 0 };

    TEST_ASSERT_NOT_NULL(value.data);
    TEST_ASSERT_EQUAL_size_t(0, value.length);
}

void TestStringNonEmptyInitialization(void)
{
    const char text[] = "Hello";
    const emex_string value = { .data = text, .length = sizeof(text) - 1, .metadata = 0 };

    TEST_ASSERT_EQUAL_PTR(text, value.data);
    TEST_ASSERT_EQUAL_size_t(5, value.length);
}

void TestStringNonNullDataWithMaximumLength(void)
{
    const char text[] = "x";
    const emex_string value = { .data = text, .length = SIZE_MAX, .metadata = 0 };

    TEST_ASSERT_EQUAL_PTR(text, value.data);
    TEST_ASSERT_EQUAL_size_t(SIZE_MAX, value.length);
}

void TestStringNonNullDataWithSingleByteLength(void)
{
    const char text[] = "x";
    const emex_string value = { .data = text, .length = 1, .metadata = 0 };

    TEST_ASSERT_EQUAL_PTR(text, value.data);
    TEST_ASSERT_EQUAL_size_t(1, value.length);
}
