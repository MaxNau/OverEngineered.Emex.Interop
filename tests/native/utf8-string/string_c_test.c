#include <assert.h>
#include <stddef.h>
#include <string.h>

#include <emex/interop/string.h>

int main(void)
{
    const char text[] = "Hello";

    emex_utf8_string value = {
        .data = text,
        .length = sizeof(text) - 1
    };

    assert(value.data == text);
    assert(value.length == 5);
    assert(memcmp(value.data, "Hello", value.length) == 0);

    return 0;
}
