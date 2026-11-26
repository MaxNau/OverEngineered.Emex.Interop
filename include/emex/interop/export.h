#ifndef EMEX_INTEROP_EXPORT_H
#define EMEX_INTEROP_EXPORT_H

#if defined(EMEX_INTEROP_STATIC)

#define EMEX_INTEROP_API

#elif defined(_WIN32)

#if defined(EMEX_INTEROP_EXPORTS)
#define EMEX_INTEROP_API __declspec(dllexport)
#else
#define EMEX_INTEROP_API __declspec(dllimport)
#endif

#elif defined(__GNUC__) || defined(__clang__)

#define EMEX_INTEROP_API __attribute__((visibility("default")))

#else

#define EMEX_INTEROP_API

#endif

#if defined(_WIN32)
#define EMEX_INTEROP_CALL __cdecl
#else
#define EMEX_INTEROP_CALL
#endif

#endif
