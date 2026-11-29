#pragma once

#include "string.h"
#include <string_view>

namespace emex::interop
{
    inline emex_utf8_string MakeUtf8String(
        std::string_view value) noexcept
    {
        return {
            value.data(),
            value.size()
        };
    }

    inline emex_utf8_string MakeUtf8String(
        std::u8string_view value) noexcept
    {
        return {
            reinterpret_cast<const char*>(value.data()),
            value.size()
        };
    }
}
