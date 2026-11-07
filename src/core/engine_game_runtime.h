#ifndef CORE_ENGINE_GAME_RUNTIME_H
#define CORE_ENGINE_GAME_RUNTIME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_game_runtime_defs.h"
#include "core/engine_result.h"
#include "core/game_module_api_types.h"
#include "core/game_module_loader.h"
#include "core/string_view.h"
#include "memory/allocator.h"

typedef struct EngineGameRuntime EngineGameRuntime;

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_create(
    Allocator *allocator,
    EngineGameRuntime **out_runtime);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_destroy(
    EngineGameRuntime *runtime);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_load_module(
    EngineGameRuntime *runtime,
    const char *module_name_or_path,
    const DynamicLibraryVTable *dl_vtable,
    void *dl_backend_state,
    const EngineGameHostServices *services);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_bind_api(
    EngineGameRuntime *runtime,
    const EngineGameModuleApi *api,
    const EngineGameHostServices *services);

ENGINE_API ENGINE_NODISCARD bool engine_game_runtime_is_loaded(
    const EngineGameRuntime *runtime);

ENGINE_API ENGINE_NODISCARD bool engine_game_runtime_wants_mouse_capture(
    const EngineGameRuntime *runtime);

ENGINE_API void engine_game_runtime_focus_changed(
    EngineGameRuntime *runtime,
    bool has_focus);

ENGINE_API void engine_game_runtime_resize(
    EngineGameRuntime *runtime,
    uint32_t width,
    uint32_t height);

ENGINE_API void engine_game_runtime_handle_key_down(
    EngineGameRuntime *runtime,
    uint32_t scancode);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_load_scene(
    EngineGameRuntime *runtime,
    const char *scene_uri);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_fixed_update(
    EngineGameRuntime *runtime,
    float fixed_delta_seconds);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_render_extract(
    EngineGameRuntime *runtime,
    float fixed_delta_seconds);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_render(
    EngineGameRuntime *runtime,
    uint64_t frame_id,
    float frame_delta_seconds,
    float render_alpha);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_save_snapshot(
    EngineGameRuntime *runtime,
    StringView uri,
    uint32_t variant);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_save_state(
    EngineGameRuntime *runtime,
    const char *save_uri);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_load_state(
    EngineGameRuntime *runtime,
    const char *save_uri);

ENGINE_API ENGINE_NODISCARD const EngineGameModuleDescriptor *engine_game_runtime_descriptor(
    const EngineGameRuntime *runtime);

ENGINE_API ENGINE_NODISCARD EngineResult engine_game_runtime_shutdown(
    EngineGameRuntime *runtime);

#endif
