#ifndef CORE_ENGINE_EXPORT_DEFS_H
#define CORE_ENGINE_EXPORT_DEFS_H

#if defined(_WIN32) || defined(__CYGWIN__)
    #if defined(ENGINE_BUILD_DLL)
        #define ENGINE_API __declspec(dllexport)
    #elif defined(ENGINE_USE_DLL)
        #define ENGINE_API __declspec(dllimport)
    #else
        #define ENGINE_API
    #endif
#else
    #if defined(__GNUC__) && __GNUC__ >= 4
        #define ENGINE_API __attribute__((visibility("default")))
    #else
        #define ENGINE_API
    #endif
#endif

#endif
