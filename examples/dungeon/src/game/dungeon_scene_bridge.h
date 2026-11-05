#ifndef GAME_DUNGEON_SCENE_BRIDGE_H
#define GAME_DUNGEON_SCENE_BRIDGE_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "ecs/ecs_world.h"
#include "game/dungeon_game.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

ENGINE_NODISCARD EngineResult dungeon_scene_bridge_apply_text(
    DungeonGame *game,
    const char *json_text,
    size_t text_length);

ENGINE_NODISCARD EngineResult dungeon_scene_bridge_load_vfs(
    DungeonGame *game,
    const VfsContext *vfs,
    StringView uri,
    Allocator *scratch_allocator);

ENGINE_NODISCARD EngineResult dungeon_scene_bridge_populate_ecs(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    const char *json_text,
    size_t text_length,
    bool *out_is_dungeon_scene);

ENGINE_NODISCARD bool dungeon_scene_bridge_is_external_scene(
    const char *json_text,
    size_t text_length);

ENGINE_NODISCARD EngineResult dungeon_scene_bridge_load_ecs_vfs(
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    DungeonGame *optional_dungeon,
    const VfsContext *vfs,
    StringView uri,
    Allocator *scratch_allocator,
    bool *out_is_dungeon_scene);

#endif
