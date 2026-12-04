#include <unity.h>
#include <emex/interop/string.h>

void TestStringDataStoresPointers(void)
{
	const char text[] = "Hello";
	const uint16_t utf16[] = { 'H', 'i', 0 };
	const uint32_t utf32[] = { 'H', 'i', 0 };
	const emex_string value = { .data = text, .length = sizeof(text) - 1, .metadata = 0 };
	const emex_string value16 = { .data = utf16, .length = sizeof(utf16) - sizeof(utf16[0]), .metadata = 0 };
	const emex_string value32 = { .data = utf32, .length = sizeof(utf32) - sizeof(utf32[0]), .metadata = 0 };

	TEST_ASSERT_EQUAL_PTR(text, value.data);
	TEST_ASSERT_EQUAL_PTR(utf16, value16.data);
	TEST_ASSERT_EQUAL_PTR(utf32, value32.data);
	TEST_ASSERT_EQUAL_size_t(5, value.length);
	TEST_ASSERT_EQUAL_size_t(2 * sizeof(uint16_t), value16.length);
	TEST_ASSERT_EQUAL_size_t(2 * sizeof(uint32_t), value32.length);
}

void TestStringDataAllowsNullWithNonzeroLength(void)
{
	const emex_string value = { .data = NULL, .length = 5, .metadata = 0 };

	TEST_ASSERT_NULL(value.data);
	TEST_ASSERT_EQUAL_size_t(5, value.length);
}

void TestStringDataPreservesPointerOnCopy(void)
{
	const char text[] = "Hello";
	const emex_string original = { .data = text, .length = 5, .metadata = 0 };
	const emex_string copy = original;

	TEST_ASSERT_EQUAL_PTR(original.data, copy.data);
}
