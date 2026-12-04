#include <unity.h>

void TestUtf8String(void);
void TestStringDataStoresPointers(void);
void TestStringDataAllowsNullWithNonzeroLength(void);
void TestStringDataPreservesPointerOnCopy(void);
void TestStringZeroInitialization(void);
void TestStringAbsentInitialization(void);
void TestStringEmptyPresentInitialization(void);
void TestStringNonEmptyInitialization(void);
void TestStringNonNullDataWithMaximumLength(void);
void TestStringNonNullDataWithSingleByteLength(void);
void TestStringLayout(void);
void TestStringLengthBoundaries(void);
void TestStringLengthAboveUint32Maximum(void);
void TestStringLengthWithoutNullTerminator(void);
void TestStringLengthIncludesEmbeddedNull(void);
void TestStringMetadataZero(void);
void TestStringMetadataStoresValue(void);
void TestStringMetadataPreservedOnCopy(void);
void TestStringMetadataStoresUnknownBits(void);
void TestStringMetadataStoresHighAndLowBits(void);

void setUp(void)
{
}

void tearDown(void)
{
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(TestUtf8String);
    RUN_TEST(TestStringDataStoresPointers);
    RUN_TEST(TestStringDataAllowsNullWithNonzeroLength);
    RUN_TEST(TestStringDataPreservesPointerOnCopy);
    RUN_TEST(TestStringZeroInitialization);
    RUN_TEST(TestStringAbsentInitialization);
    RUN_TEST(TestStringEmptyPresentInitialization);
    RUN_TEST(TestStringNonEmptyInitialization);
    RUN_TEST(TestStringNonNullDataWithMaximumLength);
    RUN_TEST(TestStringNonNullDataWithSingleByteLength);
    RUN_TEST(TestStringLayout);
    RUN_TEST(TestStringLengthBoundaries);
    RUN_TEST(TestStringLengthAboveUint32Maximum);
    RUN_TEST(TestStringLengthWithoutNullTerminator);
    RUN_TEST(TestStringLengthIncludesEmbeddedNull);
    RUN_TEST(TestStringMetadataZero);
    RUN_TEST(TestStringMetadataStoresValue);
    RUN_TEST(TestStringMetadataPreservedOnCopy);
    RUN_TEST(TestStringMetadataStoresUnknownBits);
    RUN_TEST(TestStringMetadataStoresHighAndLowBits);
    return UNITY_END();
}
