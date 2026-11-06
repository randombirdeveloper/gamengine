#ifndef CORE_GAME_MODULE_LOADER_H
#define CORE_GAME_MODULE_LOADER_H

#include "core/compiler_attributes.h"
#include "core/game_module_api_types.h"
#include "platform/dynamic_library.h"

typedef struct GameModuleLoader {
    DynamicLibrary library;
    EngineGameModuleApi api;
    EngineGameModuleDescriptor descriptor;
    bool is_loaded;
} GameModuleLoader;

ENGINE_NODISCARD EngineResult game_module_loader_open(
    GameModuleLoader *loader,
    const DynamicLibraryVTable *vtable,
    void *backend_state,
    const char *library_path);

ENGINE_NODISCARD const EngineGameModuleApi *game_module_loader_api(
    const GameModuleLoader *loader);

ENGINE_NODISCARD const EngineGameModuleDescriptor *game_module_loader_descriptor(
    const GameModuleLoader *loader);

ENGINE_NODISCARD EngineResult game_module_loader_close(GameModuleLoader *loader);

#endif
