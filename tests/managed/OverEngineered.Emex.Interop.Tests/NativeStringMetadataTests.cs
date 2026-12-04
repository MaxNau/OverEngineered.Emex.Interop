namespace OverEngineered.Emex.Interop.Tests;

public sealed class NativeStringMetadataTests
{
    [Test]
    public async Task DefaultMetadataMatchesCAbiDefaults()
    {
        var metadata = default(NativeStringMetadata);

        await Assert.That(metadata.Value).IsEqualTo(0UL);
        await Assert.That(metadata.Encoding).IsEqualTo(NativeStringEncoding.Utf8);
        await Assert.That(metadata.Ownership).IsEqualTo(NativeStringOwnership.Borrowed);
        await Assert.That(metadata.IsNullTerminated).IsFalse();
        await Assert.That(metadata.IsValid).IsTrue();
    }

    [Test]
    public async Task EncodingValuesMatchCAbi()
    {
        var utf8Value = (byte)NativeStringEncoding.Utf8;
        var utf16Value = (byte)NativeStringEncoding.Utf16;
        var utf32Value = (byte)NativeStringEncoding.Utf32;
        await Assert.That(utf8Value).IsEqualTo((byte)0);
        await Assert.That(utf16Value).IsEqualTo((byte)1);
        await Assert.That(utf32Value).IsEqualTo((byte)2);

        await Assert.That(NativeStringMetadata.CodeUnitSize(NativeStringEncoding.Utf8)).IsEqualTo((nuint)1);
        await Assert.That(NativeStringMetadata.CodeUnitSize(NativeStringEncoding.Utf16)).IsEqualTo((nuint)2);
        await Assert.That(NativeStringMetadata.CodeUnitSize(NativeStringEncoding.Utf32)).IsEqualTo((nuint)4);
        await Assert.That(NativeStringMetadata.CodeUnitSize((NativeStringEncoding)3)).IsEqualTo((nuint)0);
    }

    [Test]
    public async Task OwnershipValuesMatchCAbi()
    {
        var borrowedValue = (byte)NativeStringOwnership.Borrowed;
        var ownedValue = (byte)NativeStringOwnership.Owned;
        var sharedValue = (byte)NativeStringOwnership.Shared;
        await Assert.That(borrowedValue).IsEqualTo((byte)0);
        await Assert.That(ownedValue).IsEqualTo((byte)1);
        await Assert.That(sharedValue).IsEqualTo((byte)2);
    }

    [Test]
    public async Task WithMethodsUpdateOnlyTheirField()
    {
        var metadata = default(NativeStringMetadata)
            .WithEncoding(NativeStringEncoding.Utf32)
            .WithOwnership(NativeStringOwnership.Shared)
            .WithNullTerminated(true);

        await Assert.That(metadata.Encoding).IsEqualTo(NativeStringEncoding.Utf32);
        await Assert.That(metadata.Ownership).IsEqualTo(NativeStringOwnership.Shared);
        await Assert.That(metadata.IsNullTerminated).IsTrue();
        await Assert.That(metadata.Value).IsEqualTo(0x602UL);
        await Assert.That(metadata.IsValid).IsTrue();
    }

    [Test]
    public async Task IsValidRejectsUndefinedFieldsAndReservedBits()
    {
        await Assert.That(new NativeStringMetadata(3UL).IsValid).IsFalse();
        await Assert.That(new NativeStringMetadata(3UL << 8).IsValid).IsFalse();
        await Assert.That(new NativeStringMetadata(1UL << 11).IsValid).IsFalse();
    }
}
