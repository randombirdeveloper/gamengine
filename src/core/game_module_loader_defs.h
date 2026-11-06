#ifndef CORE_GAME_MODULE_LOADER_DEFS_H
#define CORE_GAME_MODULE_LOADER_DEFS_H

#define GAME_MODULE_LOADER_QUERY_SYMBOL "engine_game_module_query"
#define GAME_MODULE_LOADER_ABI_MAJOR 2U
#define GAME_MODULE_LOADER_ABI_MINOR 0U

#if defined(_WIN32) || defined(__CYGWIN__)
    #define ENGINE_MODULE_EXPORT __declspec(dllexport)
#else
    #define ENGINE_MODULE_EXPORT __attribute__((visibility("default")))
#endif

#endif
