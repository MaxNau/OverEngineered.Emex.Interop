#include <cassert>
#include <cstring>
#include <type_traits>

#include <emex/interop/string.h>

static_assert(std::is_standard_layout_v<emex_utf8_string>);
static_assert(std::is_trivially_copyable_v<emex_utf8_string>);

int main()
{
    const char text[] = "Hello";

    emex_utf8_string value{
        text,
        sizeof(text) - 1
    };

    assert(value.data == text);
    assert(value.length == 5);
    assert(std::memcmp(value.data, "Hello", value.length) == 0);

    return 0;
}
