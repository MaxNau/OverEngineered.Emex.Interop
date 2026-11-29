
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace OverEngineered.Emex.Interop.Tests;

public sealed class NativeUtf8StringTests
{
    // Nullability and construction

    [Test]
    public async Task Default_IsAbsent()
    {
        var value = default(NativeUtf8String);

        await Assert.That(value.IsNull).IsTrue();
        await Assert.That(value.IsEmpty).IsTrue();
        await Assert.That(value.Length).IsEqualTo((nuint)0);
        await Assert.That(value.AsSpan().IsEmpty).IsTrue();
        await Assert.That(value.GetString()).IsNull();
        await Assert.That(value.ToString()).IsEqualTo(string.Empty);
    }

    [Test]
    public async Task Constructor_NullWithZeroLength_IsAbsent()
    {
        var value = CreateFromNull(0);

        await Assert.That(value.IsNull).IsTrue();
        await Assert.That(value.IsEmpty).IsTrue();
        await Assert.That(value.Length).IsEqualTo((nuint)0);
        await Assert.That(value.AsSpan().IsEmpty).IsTrue();
        await Assert.That(value.GetString()).IsNull();
        await Assert.That(value.ToString()).IsEqualTo(string.Empty);
    }

    [Test]
    public async Task Constructor_NullWithNonZeroLength_Throws()
    {
        await Assert.That(() => CreateFromNull(1))
            .Throws<ArgumentException>();
    }

    [Test]
    public async Task Constructor_NullWithMaximumLength_Throws()
    {
        await Assert.That(() => CreateFromNull(nuint.MaxValue))
            .Throws<ArgumentException>();
    }

    [Test]
    public async Task Constructor_NullWithException_HasCorrectParameterName()
    {
        try
        {
            CreateFromNull(1);
            throw new InvalidOperationException("Expected ArgumentException.");
        }
        catch (ArgumentException exception)
        {
            await Assert.That(exception.ParamName).IsEqualTo("length");
        }
    }

    [Test]
    public async Task Constructor_NonNullWithZeroLength_IsPresentAndEmpty()
    {
        using var memory = new NativeBytes([]);

        var value = memory.CreateView();

        await Assert.That(value.IsNull).IsFalse();
        await Assert.That(value.IsEmpty).IsTrue();
        await Assert.That(value.Length).IsEqualTo((nuint)0);
        await Assert.That(value.AsSpan().IsEmpty).IsTrue();
        await Assert.That(value.GetString()).IsEqualTo(string.Empty);
        await Assert.That(value.ToString()).IsEqualTo(string.Empty);
    }

    // UTF-8 round trips

    [Test]
    [Arguments("")]
    [Arguments("a")]
    [Arguments("hello")]
    [Arguments("Hello, World!")]
    [Arguments("0")]
    [Arguments(" \t\r\n")]
    [Arguments("\0")]
    [Arguments("\0hello")]
    [Arguments("hello\0")]
    [Arguments("a\0b")]
    [Arguments("\0\0\0")]
    [Arguments("é")]
    [Arguments("€")]
    [Arguments("日本語")]
    [Arguments("Привет")]
    [Arguments("مرحبا")]
    [Arguments("हिन्दी")]
    [Arguments("🌍")]
    [Arguments("👨‍👩‍👧‍👦")]
    [Arguments("e\u0301")]
    [Arguments("\u00E9")]
    [Arguments("\uFEFF")]
    [Arguments("\u007F")]
    [Arguments("\u0080")]
    [Arguments("\u07FF")]
    [Arguments("\u0800")]
    [Arguments("\uD7FF")]
    [Arguments("\uE000")]
    [Arguments("\uFFFF")]
    [Arguments("\U00010000")]
    [Arguments("\U0010FFFF")]
    public async Task ValidUtf8_RoundTrips(string text)
    {
        var bytes = Encoding.UTF8.GetBytes(text);
        using var memory = new NativeBytes(bytes);

        var value = memory.CreateView();

        await Assert.That(value.IsNull).IsFalse();
        await Assert.That(value.IsEmpty).IsEqualTo(bytes.Length == 0);
        await Assert.That(value.Length).IsEqualTo((nuint)bytes.Length);
        await Assert.That(value.AsSpan().SequenceEqual(bytes)).IsTrue();
        await Assert.That(value.GetString()).IsEqualTo(text);
        await Assert.That(value.ToString()).IsEqualTo(text);
    }

    [Test]
    public async Task Length_IsMeasuredInBytes_NotCharacters()
    {
        const string text = "Aé€🌍";

        var bytes = Encoding.UTF8.GetBytes(text);
        using var memory = new NativeBytes(bytes);

        var value = memory.CreateView();

        await Assert.That(value.Length).IsEqualTo((nuint)bytes.Length);
        await Assert.That(value.Length).IsEqualTo((nuint)10);
    }

    // UTF-8 malformed input

    [Test]
    public async Task InvalidUtf8_InvalidLeadingByte_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0x80]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_InvalidLeadingBytes_UsesReplacementCharacters()
    {
        using var memory = new NativeBytes([0xFE, 0xFF]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_InvalidContinuationByte_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xC3, 0x28]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD(");
    }

    [Test]
    public async Task InvalidUtf8_InvalidContinuationInThreeByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xE2, 0x28, 0xA1]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD(\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_TruncatedTwoByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xC3]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_TruncatedThreeByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xE2, 0x82]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_TruncatedFourByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xF0, 0x9F, 0x8C]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_OverlongTwoByteSequence_UsesReplacementCharacters()
    {
        using var memory = new NativeBytes([0xC0, 0xAF]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_OverlongThreeByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xE0, 0x80, 0xAF]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo("\uFFFD\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_OverlongFourByteSequence_UsesReplacementCharacter()
    {
        using var memory = new NativeBytes([0xF0, 0x80, 0x80, 0xAF]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo(
            "\uFFFD\uFFFD\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_EncodedSurrogate_UsesReplacementCharacters()
    {
        using var memory = new NativeBytes([0xED, 0xA0, 0x80]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo(
            "\uFFFD\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_CodePointAboveUnicodeMaximum_UsesReplacementCharacters()
    {
        using var memory = new NativeBytes([0xF4, 0x90, 0x80, 0x80]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo(
            "\uFFFD\uFFFD\uFFFD\uFFFD");
    }

    [Test]
    public async Task InvalidUtf8_FiveByteSequence_UsesReplacementCharacters()
    {
        using var memory = new NativeBytes([0xF8, 0x88, 0x80, 0x80, 0x80]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo(
            "\uFFFD\uFFFD\uFFFD\uFFFD\uFFFD");
    }

    // Span behavior

    [Test]
    public async Task AsSpan_ReturnsCorrectBytes()
    {
        using var memory = new NativeBytes([1, 2, 3, 4]);

        var value = memory.CreateView();

        await Assert.That(value.AsSpan().Length).IsEqualTo(4);
        await Assert.That(value.AsSpan()[0]).IsEqualTo((byte)1);
        await Assert.That(value.AsSpan()[3]).IsEqualTo((byte)4);
    }

    [Test]
    public async Task AsSpan_DoesNotCopyUnderlyingMemory()
    {
        using var memory = new NativeBytes([1, 2, 3]);

        var value = memory.CreateView();
        var span = value.AsSpan();

        memory.SetByte(0, 42);

        await Assert.That(span[0]).IsEqualTo((byte)42);
    }

    [Test]
    public async Task AsSpan_LengthExceedingIntMax_Throws()
    {
        using var memory = new NativeBytes([0]);

        var value = memory.CreateView((nuint)int.MaxValue + 1);

        await Assert.That(() => value.AsSpan().Length)
            .Throws<OverflowException>();
    }

    [Test]
    public async Task AsSpan_MaximumNativeLength_Throws()
    {
        using var memory = new NativeBytes([0]);

        var value = memory.CreateView(nuint.MaxValue);

        await Assert.That(() => value.AsSpan().Length)
            .Throws<OverflowException>();
    }

    // String conversion

    [Test]
    public async Task GetString_Absent_ReturnsNull()
    {
        var value = default(NativeUtf8String);

        await Assert.That(value.GetString()).IsNull();
    }

    [Test]
    public async Task ToString_Absent_ReturnsEmptyString()
    {
        var value = default(NativeUtf8String);

        await Assert.That(value.ToString()).IsEqualTo(string.Empty);
    }

    [Test]
    public async Task GetString_Empty_ReturnsEmptyString()
    {
        using var memory = new NativeBytes([]);

        var value = memory.CreateView();

        await Assert.That(value.GetString()).IsEqualTo(string.Empty);
    }

    [Test]
    public async Task ToString_Empty_ReturnsEmptyString()
    {
        using var memory = new NativeBytes([]);

        var value = memory.CreateView();

        await Assert.That(value.ToString()).IsEqualTo(string.Empty);
    }

    // ABI layout

    [Test]
    public async Task Layout_SizeMatchesNativeStructure()
    {
        await Assert.That(Unsafe.SizeOf<NativeUtf8String>())
            .IsEqualTo(2 * IntPtr.Size);

        await Assert.That(Marshal.SizeOf<NativeUtf8String>())
            .IsEqualTo(2 * IntPtr.Size);
    }

    [Test]
    public async Task Layout_DataOffsetMatchesNativeStructure()
    {
        await Assert.That(Marshal.OffsetOf<NativeUtf8String>("_data"))
            .IsEqualTo(IntPtr.Zero);
    }

    [Test]
    public async Task Layout_LengthOffsetMatchesNativeStructure()
    {
        await Assert.That(Marshal.OffsetOf<NativeUtf8String>("_length"))
            .IsEqualTo(nint.Size);
    }

    [Test]
    public async Task Layout_FieldTypesMatchNativeStructure()
    {
        var dataField = typeof(NativeUtf8String).GetField(
            "_data",
            System.Reflection.BindingFlags.Instance |
            System.Reflection.BindingFlags.NonPublic);

        var lengthField = typeof(NativeUtf8String).GetField(
            "_length",
            System.Reflection.BindingFlags.Instance |
            System.Reflection.BindingFlags.NonPublic);

        await Assert.That(dataField).IsNotNull();
        await Assert.That(lengthField).IsNotNull();

        await Assert.That(dataField!.FieldType).IsEqualTo(typeof(byte*));
        await Assert.That(lengthField!.FieldType).IsEqualTo(typeof(nuint));
    }

    private static unsafe NativeUtf8String CreateFromNull(nuint length) =>
        new(null, length);

    private sealed unsafe class NativeBytes : IDisposable
    {
        private readonly byte* _data;
        private readonly int _length;

        public NativeBytes(ReadOnlySpan<byte> source)
        {
            _length = source.Length;

            // Allocate at least one byte so an empty view has a non-null pointer.
            _data = (byte*)NativeMemory.Alloc((nuint)Math.Max(1, _length));

            if (_data is null)
            {
                throw new OutOfMemoryException();
            }

            source.CopyTo(new Span<byte>(_data, _length));
        }

        public NativeUtf8String CreateView() =>
            CreateView((nuint)_length);

        public NativeUtf8String CreateView(nuint length) =>
            new(_data, length);

        public void SetByte(int index, byte value)
        {
            if ((uint)index >= (uint)_length)
            {
                throw new ArgumentOutOfRangeException(nameof(index));
            }

            _data[index] = value;
        }

        public void Dispose() =>
            NativeMemory.Free(_data);
    }
}
