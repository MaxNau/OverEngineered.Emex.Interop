using System.Runtime.InteropServices;
using System.Text;

namespace OverEngineered.Emex.Interop.Tests;

public sealed class NativeStringTests
{
    [Test]
    public async Task NativeString_DecodesUtf8()
    {
        using var memory = new NativeStringMemory(Encoding.UTF8.GetBytes("München 🌍"));
        var value = memory.CreateString(NativeStringEncoding.Utf8);

        await Assert.That(value.Encoding).IsEqualTo(NativeStringEncoding.Utf8);
        await Assert.That(value.Length).IsEqualTo((nuint)Encoding.UTF8.GetByteCount("München 🌍"));
        await Assert.That(value.GetString()).IsEqualTo("München 🌍");
    }

    [Test]
    public async Task NativeString_PreservesAbiMetadata()
    {
        using var memory = new NativeStringMemory([0x41, 0x00]);
        var metadata = default(NativeStringMetadata)
            .WithEncoding(NativeStringEncoding.Utf16)
            .WithOwnership(NativeStringOwnership.Borrowed);
        var value = memory.CreateString(metadata);

        await Assert.That(value.Metadata.Value).IsEqualTo(metadata.Value);
        await Assert.That(value.Encoding).IsEqualTo(NativeStringEncoding.Utf16);
        await Assert.That(value.Ownership).IsEqualTo(NativeStringOwnership.Borrowed);
    }

    [Test]
    public async Task NativeString_DecodesNativeEndianUtf16()
    {
        const string text = "A山🌍";
        var encoding = BitConverter.IsLittleEndian
            ? Encoding.Unicode
            : Encoding.BigEndianUnicode;
        using var memory = new NativeStringMemory(encoding.GetBytes(text));
        var value = memory.CreateString(NativeStringEncoding.Utf16);

        await Assert.That(value.GetString()).IsEqualTo(text);
    }

    [Test]
    public async Task NativeString_DecodesNativeEndianUtf32()
    {
        const string text = "A山🌍";
        var encoding = new UTF32Encoding(!BitConverter.IsLittleEndian, byteOrderMark: false);
        using var memory = new NativeStringMemory(encoding.GetBytes(text));
        var value = memory.CreateString(NativeStringEncoding.Utf32);

        await Assert.That(value.GetString()).IsEqualTo(text);
    }

    [Test]
    public async Task NativeString_Utf16RejectsInvalidByteLength()
    {
        using var memory = new NativeStringMemory([0x41]);

        await Assert.That(() => memory.CreateString(NativeStringEncoding.Utf16))
            .Throws<ArgumentException>();
    }

    [Test]
    public async Task NativeString_AbsentIsNullAndUnknownEncodingIsRejected()
    {
        var absent = default(NativeString);
        await Assert.That(absent.IsAbsent).IsTrue();
        await Assert.That(absent.GetString()).IsNull();

        await Assert.That(CreateWithUnsupportedEncoding)
            .Throws<ArgumentOutOfRangeException>();
    }

    [Test]
    public async Task Layout_MatchesNativeAbiTypes()
    {
        await Assert.That(Marshal.SizeOf<NativeString>())
            .IsEqualTo(2 * IntPtr.Size + sizeof(ulong));
        await Assert.That(Marshal.OffsetOf<NativeString>("_data"))
            .IsEqualTo(IntPtr.Zero);
        await Assert.That(Marshal.OffsetOf<NativeString>("_length"))
            .IsEqualTo(nint.Size);
        await Assert.That(Marshal.OffsetOf<NativeString>("_metadata"))
            .IsEqualTo(2 * IntPtr.Size);
        await Assert.That(Marshal.SizeOf<NativeStringMetadata>())
            .IsEqualTo(sizeof(ulong));
    }

    private static unsafe NativeString CreateWithUnsupportedEncoding() =>
        new(null, 0, (NativeStringEncoding)255);

    private sealed unsafe class NativeStringMemory : IDisposable
    {
        private readonly void* _data;
        private readonly int _length;

        public NativeStringMemory(ReadOnlySpan<byte> bytes)
        {
            _length = bytes.Length;
            _data = NativeMemory.Alloc((nuint)Math.Max(_length, 1));
            if (_data is null)
            {
                throw new OutOfMemoryException();
            }

            bytes.CopyTo(new Span<byte>(_data, _length));
        }

        public NativeString CreateString(NativeStringEncoding encoding) =>
            new(_data, (nuint)_length, encoding);

        public NativeString CreateString(NativeStringMetadata metadata) =>
            new(_data, (nuint)_length, metadata);

        public void Dispose() => NativeMemory.Free(_data);
    }
}
