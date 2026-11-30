using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace OverEngineered.Emex.Interop.Tests;

internal static partial class NativeContractClient
{
    public static TAbi Get<TAbi>(int id)
        where TAbi : unmanaged
    {
        var address = GetContract(id);
        if (address == nint.Zero)
        {
            throw new InvalidOperationException($"Native contract ID {id} was not found.");
        }

        return Marshal.PtrToStructure<TAbi>(address);
    }

    [LibraryImport(
        "emex_interop_test_fixtures",
        EntryPoint = "emex_test_get_contract")]
    [UnmanagedCallConv(CallConvs = [typeof(CallConvCdecl)])]
    private static partial nint GetContract(int id);
}
