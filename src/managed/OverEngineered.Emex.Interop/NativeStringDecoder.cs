using System.Runtime.InteropServices;
using System.Text;

namespace OverEngineered.Emex.Interop;

internal static class NativeStringDecoder
{
    // Native byte order is the process byte order, so UTF-32 only needs the matching endianness.
    private static readonly Encoding Utf32NativeOrder = BitConverter.IsLittleEndian
        ? Encoding.UTF32
        : new UTF32Encoding(bigEndian: true, byteOrderMark: false);

    public static void ValidateEncoding(NativeStringEncoding encoding)
    {
        if (NativeStringMetadata.CodeUnitSize(encoding) == 0)
        {
            throw new ArgumentOutOfRangeException(nameof(encoding), encoding, "Unsupported native string encoding.");
        }
    }

    /// <summary>Reinterprets UTF-16 bytes as characters without copying.</summary>
    public static ReadOnlySpan<char> AsChars(ReadOnlySpan<byte> data, NativeStringEncoding encoding)
    {
        if (encoding != NativeStringEncoding.Utf16)
        {
            throw new InvalidOperationException($"The native string is {encoding}, not UTF-16.");
        }

        return MemoryMarshal.Cast<byte, char>(
            RequireWholeCodeUnits(data, checked((int)NativeStringMetadata.CodeUnitSize(encoding))));
    }

    /// <summary>Copies the bytes into a .NET (UTF-16) string. UTF-16 input is copied as-is.</summary>
    public static string Decode(ReadOnlySpan<byte> data, NativeStringEncoding encoding) => encoding switch
    {
        NativeStringEncoding.Utf8 => Encoding.UTF8.GetString(data),
        NativeStringEncoding.Utf16 => AsChars(data, encoding).ToString(),
        NativeStringEncoding.Utf32 => Utf32NativeOrder.GetString(
            RequireWholeCodeUnits(data, checked((int)NativeStringMetadata.CodeUnitSize(encoding)))),
        _ => throw new ArgumentOutOfRangeException(nameof(encoding), encoding, "Unsupported native string encoding.")
    };

    private static ReadOnlySpan<byte> RequireWholeCodeUnits(ReadOnlySpan<byte> data, int unitSize)
    {
        if (data.Length % unitSize != 0)
        {
            throw new InvalidOperationException($"The native string byte length must be a multiple of {unitSize}.");
        }

        return data;
    }
}
