#ifndef GAME_DUNGEON_SCENE_BRIDGE_H
#define GAME_DUNGEON_SCENE_BRIDGE_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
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

#endif
