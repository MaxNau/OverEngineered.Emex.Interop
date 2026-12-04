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
    private readonly NativeStringMetadata _metadata;

    /// <summary>Creates a borrowed view over existing native memory.</summary>
    public NativeString(void* data, nuint length, NativeStringEncoding encoding)
        : this(data, length, CreateMetadata(encoding))
    {
    }

    /// <summary>Creates a view over existing native memory and its ABI metadata.</summary>
    /// <exception cref="ArgumentException">The pointer, length, alignment, or metadata is invalid.</exception>
    public NativeString(void* data, nuint length, NativeStringMetadata metadata)
    {
        if (!metadata.IsValid)
        {
            throw new ArgumentException("The string metadata is invalid.", nameof(metadata));
        }

        if (data is null && (length != 0 || metadata.IsNullTerminated))
        {
            throw new ArgumentException(
                "An absent string must have zero length and cannot be null-terminated.",
                nameof(length));
        }

        nuint codeUnitSize = NativeStringMetadata.CodeUnitSize(metadata.Encoding);
        if (length % codeUnitSize != 0)
        {
            throw new ArgumentException(
                $"The string byte length must be a multiple of {codeUnitSize}.",
                nameof(length));
        }

        if (data is not null && (nuint)data % codeUnitSize != 0)
        {
            throw new ArgumentException(
                $"The string data must be aligned to {codeUnitSize} bytes.",
                nameof(data));
        }

        _data = data;
        _length = length;
        _metadata = metadata;
    }

    /// <summary>Gets whether the string is absent.</summary>
    public bool IsNull => _data is null;

    /// <summary>Gets whether the string has no bytes, including when absent.</summary>
    public bool IsEmpty => _length == 0;

    /// <summary>Gets the length in bytes.</summary>
    public nuint Length => _length;

    /// <summary>Gets the string encoding.</summary>
    public NativeStringEncoding Encoding => _metadata.Encoding;

    /// <summary>Gets the string ownership metadata.</summary>
    public NativeStringOwnership Ownership => _metadata.Ownership;

    /// <summary>Gets the string metadata.</summary>
    public NativeStringMetadata Metadata => _metadata;

    /// <summary>Gets whether a zero code unit follows the string data.</summary>
    public bool IsNullTerminated => _metadata.IsNullTerminated;

    /// <summary>Returns the bytes without copying them. Valid only during the providing call.</summary>
    public ReadOnlySpan<byte> AsSpan() => new(_data, checked((int)_length));

    /// <summary>Returns UTF-16 characters without copying them.</summary>
    /// <exception cref="InvalidOperationException">The encoding is not UTF-16.</exception>
    public ReadOnlySpan<char> AsChars() => NativeStringDecoder.AsChars(AsSpan(), Encoding);

    /// <summary>Copies the string into a .NET string, or returns null if absent.</summary>
    public string? GetString() => IsNull ? null : NativeStringDecoder.Decode(AsSpan(), Encoding);

    /// <summary>Copies the string into a .NET string, treating an absent string as empty.</summary>
    public override string ToString() => GetString() ?? string.Empty;

    private static NativeStringMetadata CreateMetadata(NativeStringEncoding encoding)
    {
        NativeStringDecoder.ValidateEncoding(encoding);

        return new NativeStringMetadata()
            .WithEncoding(encoding)
            .WithOwnership(NativeStringOwnership.Borrowed);
    }
}
