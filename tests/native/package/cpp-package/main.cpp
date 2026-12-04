#include <emex/interop/string.h>
#include <emex/interop/version.h>
#include <emex/interop/strings/native_string.hpp>

#include <type_traits>

using emex::interop::NativeString;
using emex::interop::BorrowedNativeString;

static_assert(std::is_class_v<NativeString>);
static_assert(std::is_class_v<BorrowedNativeString>);

int main()
{
    return 0;
}
