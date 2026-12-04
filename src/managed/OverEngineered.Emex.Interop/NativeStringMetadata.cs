using System.Runtime.InteropServices;

namespace OverEngineered.Emex.Interop;

/// <summary>Metadata field of <c>emex_string</c> and <c>emex_string32</c>.</summary>
[StructLayout(LayoutKind.Sequential)]
public readonly struct NativeStringMetadata
{
    private readonly ulong _value;

    /// <summary>Wraps a raw metadata value.</summary>
    public NativeStringMetadata(ulong value) => _value = value;

    /// <summary>Gets the encoding. Meaningful only when <see cref="IsValid"/> is true.</summary>
    public NativeStringEncoding Encoding =>
        (NativeStringEncoding)Get(
            NativeStringMetadataLayout.EncodingShift,
            NativeStringMetadataLayout.EncodingWidth);

    /// <summary>Gets the ownership. Meaningful only when <see cref="IsValid"/> is true.</summary>
    public NativeStringOwnership Ownership =>
        (NativeStringOwnership)Get(
            NativeStringMetadataLayout.OwnershipShift,
            NativeStringMetadataLayout.OwnershipWidth);

    /// <summary>Gets whether a zero code unit follows the string data.</summary>
    public bool IsNullTerminated => Get(
        NativeStringMetadataLayout.NullTerminatedShift,
        NativeStringMetadataLayout.NullTerminatedWidth) != 0;

    /// <summary>Gets whether encoding and ownership are recognized and reserved bits are zero.</summary>
    public bool IsValid =>
        _value >> NativeStringMetadataLayout.ReservedShift == 0 &&
        CodeUnitSize(Encoding) != 0 &&
        Ownership is NativeStringOwnership.Borrowed
            or NativeStringOwnership.Owned
            or NativeStringOwnership.Shared;

    /// <summary>Gets the raw metadata value.</summary>
    public ulong Value => _value;

    /// <summary>Returns a copy with the encoding replaced.</summary>
    public NativeStringMetadata WithEncoding(NativeStringEncoding value) =>
        Set(
            NativeStringMetadataLayout.EncodingShift,
            NativeStringMetadataLayout.EncodingWidth,
            (ulong)value);

    /// <summary>Returns a copy with ownership replaced.</summary>
    public NativeStringMetadata WithOwnership(NativeStringOwnership value) =>
        Set(
            NativeStringMetadataLayout.OwnershipShift,
            NativeStringMetadataLayout.OwnershipWidth,
            (ulong)value);

    /// <summary>Returns a copy with the null-terminated flag replaced.</summary>
    public NativeStringMetadata WithNullTerminated(bool value) =>
        Set(
            NativeStringMetadataLayout.NullTerminatedShift,
            NativeStringMetadataLayout.NullTerminatedWidth,
            value ? 1UL : 0UL);

    /// <summary>Returns the code unit size in bytes, or zero for an undefined encoding.</summary>
    public static nuint CodeUnitSize(NativeStringEncoding encoding) => encoding switch
    {
        NativeStringEncoding.Utf8 => 1,
        NativeStringEncoding.Utf16 => 2,
        NativeStringEncoding.Utf32 => 4,
        _ => 0
    };

    private ulong Get(int shift, int width) => (_value >> shift) & Mask(width);

    private NativeStringMetadata Set(int shift, int width, ulong field)
    {
        var mask = Mask(width) << shift;
        return new((_value & ~mask) | ((field << shift) & mask));
    }

    private static ulong Mask(int width) => (1UL << width) - 1;
}
