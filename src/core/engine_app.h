#ifndef CORE_ENGINE_APP_H
#define CORE_ENGINE_APP_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_export_defs.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct EngineApp EngineApp;
typedef struct CameraController2D CameraController2D;
typedef struct DungeonGame DungeonGame;
typedef struct DungeonView DungeonView;
typedef struct EditorOverlay EditorOverlay;
typedef struct GameModuleRegistry GameModuleRegistry;

ENGINE_API ENGINE_NODISCARD EngineResult engine_app_create(
    Allocator *allocator,
    int argc,
    char **argv,
    EngineApp **out_app);

ENGINE_API ENGINE_NODISCARD EngineResult engine_app_destroy(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD EngineResult engine_app_run(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD bool engine_app_is_running(
    const EngineApp *app);

ENGINE_API ENGINE_NODISCARD CameraController2D *engine_app_get_camera_controller(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD DungeonGame *engine_app_get_dungeon_game(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD DungeonView *engine_app_get_dungeon_view(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD EditorOverlay *engine_app_get_editor_overlay(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD GameModuleRegistry *engine_app_get_game_modules(
    EngineApp *app);

ENGINE_API ENGINE_NODISCARD int engine_app_main(
    int argc,
    char **argv);

#endif
