using OverEngineered.Emex.Interop;

var metadata = default(NativeStringMetadata)
    .WithEncoding(NativeStringEncoding.Utf16)
    .WithOwnership(NativeStringOwnership.Borrowed);
if (!metadata.IsValid || metadata.Encoding != NativeStringEncoding.Utf16)
{
    return 1;
}

unsafe
{
    var value = new NativeString(null, 0, metadata);
    if (!value.IsAbsent || !value.IsEmpty || value.GetString() is not null)
    {
        return 2;
    }
}

return 0;
