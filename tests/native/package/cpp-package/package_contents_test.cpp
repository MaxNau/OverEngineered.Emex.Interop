#include <filesystem>
#include <iostream>
#include <set>
#include <string>

namespace fs = std::filesystem;

int main(int argc, char* argv[])
{
    if (argc != 2)
    {
        std::cerr << "Expected the C++ package directory.\n";
        return 2;
    }

    const fs::path package{ argv[1] };
    const std::set<std::string> expected{
        "CMakeLists.txt",
        "README.md",
        "Targets.cmake",
        "VERSION",
        "include/emex/interop/export.h",
        "include/emex/interop/string.h",
        "include/emex/interop/string_metadata.h",
        "include/emex/interop/version.h",
        "include/emex/interop/strings/borrowed_native_string.hpp",
        "include/emex/interop/strings/config.hpp",
        "include/emex/interop/strings/native_string.hpp",
        "include/emex/interop/strings/owned_native_string.hpp",
        "include/emex/interop/strings/string.hpp",
        "include/emex/interop/strings/utf8_string.hpp",
        "include/emex/interop/strings/detail/encoding_traits.hpp",
        "include/emex/interop/strings/detail/string_metadata.hpp",
        "include/emex/interop/strings/detail/string_state.hpp",
        "include/emex/interop/strings/detail/string_storage.hpp",
        "include/emex/interop/strings/detail/storage/single_block_storage.hpp",
        "include/emex/interop/strings/detail/storage/sso_storage.hpp",
        "include/emex/interop/strings/detail/storage/std_string_storage.hpp",
    };

    std::set<std::string> actual;
    for (const auto& entry : fs::recursive_directory_iterator(package))
    {
        if (entry.is_regular_file())
        {
            actual.insert(fs::relative(entry.path(), package).generic_string());
        }
    }

    if (actual != expected)
    {
        std::cerr << "C++ package contents do not match the expected files.\n";
        for (const auto& file : expected)
        {
            if (!actual.contains(file))
            {
                std::cerr << "Missing: " << file << '\n';
            }
        }
        for (const auto& file : actual)
        {
            if (!expected.contains(file))
            {
                std::cerr << "Unexpected: " << file << '\n';
            }
        }
        return 1;
    }

    return 0;
}
