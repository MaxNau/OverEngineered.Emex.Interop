namespace OverEngineered.Emex.Interop;

/// <summary>
/// Encoding identifiers used by <c>emex_string</c> and <c>emex_string32</c>.
/// </summary>
public enum NativeStringEncoding : byte
{
    Utf8 = 0,
    Utf16 = 1,
    Utf32 = 2
}
