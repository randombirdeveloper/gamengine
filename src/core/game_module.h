#ifndef CORE_GAME_MODULE_H
#define CORE_GAME_MODULE_H

#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "core/game_module_defs.h"

typedef struct GameModuleVTable {
    EngineResult (*init)(void *user_data);
    EngineResult (*update)(void *user_data, float delta_time);
    EngineResult (*render)(void *user_data);
    void (*shutdown)(void *user_data);
} GameModuleVTable;

typedef struct GameModuleDesc {
    const char *module_name;
    uint32_t version_major;
    uint32_t version_minor;
    void *user_data;
    GameModuleVTable vtable;
} GameModuleDesc;

typedef struct GameModuleRegistry {
    GameModuleDesc modules[GAME_MODULE_MAX_COUNT];
    uint32_t count;
    int32_t active_index;
    bool is_active_initialized;
} GameModuleRegistry;

ENGINE_API ENGINE_NODISCARD EngineResult game_module_registry_init(
    GameModuleRegistry *reg);

ENGINE_API ENGINE_NODISCARD EngineResult game_module_register(
    GameModuleRegistry *reg,
    const GameModuleDesc *desc);

ENGINE_API ENGINE_NODISCARD EngineResult game_module_set_active(
    GameModuleRegistry *reg,
    const char *name);

ENGINE_API ENGINE_NODISCARD const GameModuleDesc *game_module_get_active(
    const GameModuleRegistry *reg);

ENGINE_API ENGINE_NODISCARD EngineResult game_module_init_active(
    GameModuleRegistry *reg);

ENGINE_API ENGINE_NODISCARD EngineResult game_module_update_active(
    GameModuleRegistry *reg,
    float delta_time);

ENGINE_API ENGINE_NODISCARD EngineResult game_module_render_active(
    GameModuleRegistry *reg);

ENGINE_API void game_module_shutdown_active(
    GameModuleRegistry *reg);

#endif
