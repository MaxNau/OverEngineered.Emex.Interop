#include <string.h>

#include <unity.h>

#include <emex/interop/string.h>

void TestUtf8String(void)
{
    const char text[] = "Hello";

    const emex_utf8_string value = {
        .data = text,
        .length = sizeof(text) - 1
    };

    TEST_ASSERT_EQUAL_PTR(text, value.data);
    TEST_ASSERT_EQUAL_size_t(5, value.length);
    TEST_ASSERT_EQUAL_INT(0, memcmp(value.data, "Hello", value.length));
}
