using System.Runtime.InteropServices;
using System.Text;

namespace OverEngineered.Emex.Interop;

/// <summary>
/// Non-owning view of a UTF-8 string that is not null-terminated.
/// Mirrors <c>emex_utf8_string</c>.
/// </summary>
/// <remarks>
/// Valid only while the underlying memory is. The default value is an absent string.
/// </remarks>
[StructLayout(LayoutKind.Sequential)]
public readonly unsafe struct NativeUtf8String
{
    private readonly byte* _data;
    private readonly nuint _length;

    /// <summary>Creates a view over existing memory.</summary>
    /// <exception cref="ArgumentException">
    /// <paramref name="data"/> is null and <paramref name="length"/> is not zero.
    /// </exception>
    public NativeUtf8String(byte* data, nuint length)
    {
        if (data is null && length != 0)
        {
            throw new ArgumentException("An absent string must have zero length.", nameof(length));
        }

        _data = data;
        _length = length;
    }

    /// <summary>Gets whether the string is absent.</summary>
    public bool IsNull => _data is null;

    /// <summary>Gets whether the string has no bytes, including when absent.</summary>
    public bool IsEmpty => _length == 0;

    /// <summary>Gets the length in bytes.</summary>
    public nuint Length => _length;

    /// <summary>Returns the bytes without copying them.</summary>
    /// <exception cref="OverflowException">The length exceeds <see cref="int.MaxValue"/>.</exception>
    public ReadOnlySpan<byte> AsSpan() => new(_data, checked((int)_length));

    /// <summary>Copies to a managed string, or returns null if absent.</summary>
    public string? GetString() => IsNull ? null : Encoding.UTF8.GetString(AsSpan());

    /// <summary>Copies to a managed string, treating an absent string as empty.</summary>
    public override string ToString() => GetString() ?? string.Empty;
}
