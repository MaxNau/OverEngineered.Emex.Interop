using System.Runtime.InteropServices;

namespace OverEngineered.Emex.Interop;

/// <summary>
/// Borrowed, non-owning view of an encoded string. Mirrors <c>emex_string</c>.
/// </summary>
/// <remarks>
/// The native side owns the memory, and it is valid only during the call that provided it.
/// Do not store this value. Use <see cref="AsSpan"/> or <see cref="AsChars"/> inside the call,
/// or <see cref="GetString"/> to keep a copy.
/// </remarks>
[StructLayout(LayoutKind.Sequential)]
public readonly unsafe struct NativeString
{
    private readonly void* _data;
    private readonly nuint _length;
    private readonly NativeStringEncoding _encoding;

    /// <summary>
    /// Creates a view over existing native memory.
    /// </summary>
    /// <exception cref="ArgumentException">
    /// The pointer is null and the length is non-zero.
    /// </exception>
    /// <exception cref="ArgumentOutOfRangeException">
    /// The encoding is not supported.
    /// </exception>
    public NativeString(void* data, nuint length, NativeStringEncoding encoding)
    {
        if (data is null && length != 0)
        {
            throw new ArgumentException("An absent string must have zero length.", nameof(length));
        }

        NativeStringDecoder.ValidateEncoding(encoding);
        _data = data;
        _length = length;
        _encoding = encoding;
    }

    /// <summary>
    /// Gets whether the string is absent.
    /// </summary>
    public bool IsNull => _data is null;

    /// <summary>Gets whether the string has no bytes, including when absent.</summary>
    public bool IsEmpty => _length == 0;

    /// <summary>
    /// Gets the length in bytes.
    /// </summary>
    public nuint Length => _length;

    /// <summary>Gets the string encoding.</summary>
    public NativeStringEncoding Encoding => _encoding;

    /// <summary>
    /// Returns the bytes without copying them. Valid only during the providing call.
    /// </summary>
    public ReadOnlySpan<byte> AsSpan() => new(_data, checked((int)_length));

    /// <summary>
    /// Returns the UTF-16 characters without copying them. Valid only during the providing call.
    /// </summary>
    /// <exception cref="InvalidOperationException">
    /// The encoding is not UTF-16.</exception>
    /// <exception cref="ArgumentException">
    /// The byte length is not a multiple of 2.
    /// </exception>
    public ReadOnlySpan<char> AsChars() => NativeStringDecoder.AsChars(AsSpan(), _encoding);

    /// <summary>
    /// Copies the string into a .NET string that outlives the call, or returns null if absent.
    /// </summary>
    public string? GetString() => IsNull ? null : NativeStringDecoder.Decode(AsSpan(), _encoding);

    /// <summary>
    /// Copies the string into a .NET string, treating an absent string as empty.
    /// </summary>
    public override string ToString() => GetString() ?? string.Empty;
}
