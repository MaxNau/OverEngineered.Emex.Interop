using System.Runtime.InteropServices;

namespace OverEngineered.Emex.Interop;

/// <summary>
/// Borrowed, non-owning view of an encoded string. Mirrors <c>emex_string</c>.
/// </summary>
/// <remarks>
/// <para>
/// The native side owns the memory, and it is valid only during the call that provided it.
/// Do not store this value. Use <see cref="AsSpan"/> or <see cref="AsChars"/> inside the call,
/// or <see cref="GetString"/> to keep a copy.
/// </para>
/// <para>
/// Values received from native code bypass the constructors, so every read checks the value
/// first. Use <see cref="IsValid"/> to check without throwing. Only borrowed strings can be
/// created or read until a release mechanism exists for owned and shared strings.
/// </para>
/// </remarks>
[StructLayout(LayoutKind.Sequential)]
public readonly unsafe struct NativeString
{
    private const string OnlyBorrowedSupported = "Only borrowed strings are supported.";

    private readonly void* _data;
    private readonly nuint _length;
    private readonly NativeStringMetadata _metadata;

    /// <summary>Creates a borrowed view over existing native memory.</summary>
    /// <exception cref="ArgumentOutOfRangeException">The encoding is not supported.</exception>
    /// <exception cref="ArgumentException">The pointer, length, or alignment is invalid.</exception>
    public NativeString(void* data, nuint length, NativeStringEncoding encoding)
        : this(data, length, encoding, nullTerminated: false)
    {
    }

    /// <summary>Creates a borrowed view over existing native memory.</summary>
    /// <param name="data">The first code unit, or null for an absent string.</param>
    /// <param name="length">The length in bytes, excluding any terminator.</param>
    /// <param name="encoding">The string encoding.</param>
    /// <param name="nullTerminated">Whether a zero code unit follows the string data.</param>
    /// <exception cref="ArgumentOutOfRangeException">The encoding is not supported.</exception>
    /// <exception cref="ArgumentException">The pointer, length, or alignment is invalid.</exception>
    public NativeString(void* data, nuint length, NativeStringEncoding encoding, bool nullTerminated)
        : this(data, length, CreateMetadata(encoding, nullTerminated))
    {
    }

    /// <summary>Creates a view over existing native memory and its ABI metadata.</summary>
    /// <exception cref="ArgumentException">The pointer, length, alignment, or metadata is invalid.</exception>
    /// <exception cref="NotSupportedException">The metadata is not borrowed.</exception>
    public NativeString(void* data, nuint length, NativeStringMetadata metadata)
    {
        if (FindProblem(data, length, metadata) is { } problem)
        {
            throw new ArgumentException(problem.Message, problem.Parameter);
        }

        if (metadata.Ownership != NativeStringOwnership.Borrowed)
        {
            throw new NotSupportedException(OnlyBorrowedSupported);
        }

        _data = data;
        _length = length;
        _metadata = metadata;
    }

    /// <summary>
    /// Gets whether the string is absent: no data and zero length, as defined by <c>emex_string</c>.
    /// </summary>
    public bool IsAbsent => _data is null && _length == 0;

    /// <summary>Gets whether the string has no bytes, including when absent.</summary>
    public bool IsEmpty => _length == 0;

    /// <summary>Gets the length in bytes, excluding any terminator.</summary>
    public nuint Length => _length;

    /// <summary>Gets the string encoding. Meaningful only when <see cref="IsValid"/> is true.</summary>
    public NativeStringEncoding Encoding => _metadata.Encoding;

    /// <summary>Gets the string ownership. Meaningful only when <see cref="IsValid"/> is true.</summary>
    public NativeStringOwnership Ownership => _metadata.Ownership;

    /// <summary>Gets the string metadata.</summary>
    public NativeStringMetadata Metadata => _metadata;

    /// <summary>Gets whether a zero code unit follows the string data.</summary>
    public bool IsNullTerminated => _metadata.IsNullTerminated;

    /// <summary>
    /// Gets whether the value satisfies the <c>emex_string</c> rules. Does not read the data.
    /// </summary>
    public bool IsValid => FindProblem(_data, _length, _metadata) is null;

    /// <summary>Returns the bytes without copying them. Valid only during the providing call.</summary>
    /// <exception cref="InvalidOperationException">The value is not a valid <c>emex_string</c>.</exception>
    /// <exception cref="NotSupportedException">The string is not borrowed.</exception>
    public ReadOnlySpan<byte> AsSpan()
    {
        EnsureReadable();

        return Bytes();
    }

    /// <summary>Returns UTF-16 characters without copying them. Valid only during the providing call.</summary>
    /// <exception cref="InvalidOperationException">
    /// The value is not a valid <c>emex_string</c>, or the encoding is not UTF-16.
    /// </exception>
    /// <exception cref="NotSupportedException">The string is not borrowed.</exception>
    public ReadOnlySpan<char> AsChars()
    {
        EnsureReadable();

        return NativeStringDecoder.AsChars(Bytes(), Encoding);
    }

    /// <summary>Copies the string into a .NET string, or returns null if absent.</summary>
    /// <exception cref="InvalidOperationException">The value is not a valid <c>emex_string</c>.</exception>
    /// <exception cref="NotSupportedException">The string is not borrowed.</exception>
    public string? GetString()
    {
        EnsureReadable();

        return IsAbsent ? null : NativeStringDecoder.Decode(Bytes(), Encoding);
    }

    /// <summary>
    /// Copies the string into a .NET string, treating an absent, invalid, or unsupported string
    /// as empty. Use <see cref="GetString"/> to detect those cases.
    /// </summary>
    public override string ToString() =>
        IsValid && Ownership == NativeStringOwnership.Borrowed
            ? GetString() ?? string.Empty
            : string.Empty;

    private ReadOnlySpan<byte> Bytes() => new(_data, checked((int)_length));

    private void EnsureReadable()
    {
        if (FindProblem(_data, _length, _metadata) is { } problem)
        {
            throw new InvalidOperationException(problem.Message);
        }

        if (_metadata.Ownership != NativeStringOwnership.Borrowed)
        {
            throw new NotSupportedException(OnlyBorrowedSupported);
        }
    }

    private static (string Message, string Parameter)? FindProblem(
        void* data,
        nuint length,
        NativeStringMetadata metadata)
    {
        if (!metadata.IsValid)
        {
            return ("The string metadata is invalid.", nameof(metadata));
        }

        if (data is null)
        {
            return length == 0 && !metadata.IsNullTerminated
                ? null
                : ("An absent string must have zero length and cannot be null-terminated.", nameof(length));
        }

        nuint codeUnitSize = NativeStringMetadata.CodeUnitSize(metadata.Encoding);

        if (length % codeUnitSize != 0)
        {
            return ($"The string byte length must be a multiple of {codeUnitSize}.", nameof(length));
        }

        if ((nuint)data % codeUnitSize != 0)
        {
            return ($"The string data must be aligned to {codeUnitSize} bytes.", nameof(data));
        }

        return null;
    }

    private static NativeStringMetadata CreateMetadata(NativeStringEncoding encoding, bool nullTerminated)
    {
        NativeStringDecoder.ValidateEncoding(encoding);

        return new NativeStringMetadata()
            .WithEncoding(encoding)
            .WithOwnership(NativeStringOwnership.Borrowed)
            .WithNullTerminated(nullTerminated);
    }
}
