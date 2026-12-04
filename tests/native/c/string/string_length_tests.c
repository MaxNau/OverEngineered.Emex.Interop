#include <unity.h>
#include <emex/interop/string.h>

void TestStringLengthBoundaries(void)
{
    const char text[] = "A";
    const emex_string zero = { .data = text, .length = 0, .metadata = 0 };
    const emex_string one = { .data = text, .length = 1, .metadata = 0 };
    const emex_string max = { .data = NULL, .length = SIZE_MAX, .metadata = 0 };

    TEST_ASSERT_EQUAL_size_t(0, zero.length);
    TEST_ASSERT_EQUAL_size_t(1, one.length);
    TEST_ASSERT_EQUAL_size_t(SIZE_MAX, max.length);
}

void TestStringLengthAboveUint32Maximum(void)
{
#if SIZE_MAX > UINT32_MAX
    const char text[] = "A";
    const size_t length = (size_t)UINT32_MAX + 1;
    const emex_string value = { .data = text, .length = length, .metadata = 0 };

    TEST_ASSERT_EQUAL_size_t(length, value.length);
#else
    TEST_IGNORE_MESSAGE("size_t cannot represent values above UINT32_MAX");
#endif
}

void TestStringLengthWithoutNullTerminator(void)
{
    const char text[] = "Hello";
    const emex_string value = { .data = text, .length = sizeof(text) - 1, .metadata = 0 };

    TEST_ASSERT_EQUAL_size_t(5, value.length);
}

void TestStringLengthIncludesEmbeddedNull(void)
{
    const char text[] = { 'A', '\0', 'B' };
    const emex_string value = { .data = text, .length = sizeof(text), .metadata = 0 };

    TEST_ASSERT_EQUAL_size_t(3, value.length);
}
