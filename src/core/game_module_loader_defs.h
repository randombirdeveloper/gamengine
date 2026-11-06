#ifndef CORE_GAME_MODULE_LOADER_DEFS_H
#define CORE_GAME_MODULE_LOADER_DEFS_H

#include <stdint.h>

#define GAME_MODULE_LOADER_QUERY_SYMBOL "engine_game_module_query"
#define GAME_MODULE_LOADER_ABI_MAJOR 3U
#define GAME_MODULE_LOADER_ABI_MINOR 0U

#define GAME_MODULE_CAPABILITY_NONE ((uint64_t)0ULL)
#define GAME_MODULE_CAPABILITY_WINDOW ((uint64_t)(1ULL << 0))
#define GAME_MODULE_CAPABILITY_INPUT ((uint64_t)(1ULL << 1))
#define GAME_MODULE_CAPABILITY_AUDIO ((uint64_t)(1ULL << 2))
#define GAME_MODULE_CAPABILITY_ECS ((uint64_t)(1ULL << 3))
#define GAME_MODULE_CAPABILITY_VFS ((uint64_t)(1ULL << 4))
#define GAME_MODULE_CAPABILITY_I18N ((uint64_t)(1ULL << 5))
#define GAME_MODULE_HOST_CAPABILITIES_DEFAULT ((uint64_t)0x3FULL)

#define GAME_MODULE_LOCALE_KEY_ERR_CAPABILITY "locale.error.capability_missing"

#if defined(_WIN32) || defined(__CYGWIN__)
    #define ENGINE_MODULE_EXPORT __declspec(dllexport)
#else
    #define ENGINE_MODULE_EXPORT __attribute__((visibility("default")))
#endif

#endif
