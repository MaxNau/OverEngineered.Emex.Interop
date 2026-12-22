#pragma once

namespace emex::interop
{
    // The storage models. They are defined in detail/storage/. This file
    // only names them, so the models can read the settings below without
    // an include cycle. detail/string_state.hpp includes them.
    class StdStringStorage;
    class SingleBlockStorage;
    class SsoStorage;

    // How single-block strings are freed. This covers SingleBlockStorage
    // and the long strings of SsoStorage.
    //
    // ModuleSafe: every block records the function that frees it, so a
    // string can be released by a module other than the one that allocated
    // it. The header is 16 bytes, and a release compares the recorded
    // function with the local one.
    //
    // SharedHeap: a block is freed with ::operator delete by whichever
    // module releases the last reference. Every module that creates or
    // releases a NativeString must therefore use the same ::operator new
    // and ::operator delete, for example the same dynamic CRT (/MD).
    // Nothing is recorded or compared, and the header is 8 bytes.
    struct ModuleSafeBlocks
    {
    };

    struct SharedHeapBlocks
    {
    };

    using StringBlockHeap = ModuleSafeBlocks;

    // The storage model behind NativeString, OwnedNativeString and
    // SharedNativeString.
    using DefaultStringStorage = SsoStorage;
}
