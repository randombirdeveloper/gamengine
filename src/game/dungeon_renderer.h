#ifndef GAME_DUNGEON_RENDERER_H
#define GAME_DUNGEON_RENDERER_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_game.h"
#include "memory/allocator.h"
#include "renderer/passes_2d/debug_2d_pass.h"

typedef struct DungeonRendererConfig {
    float viewport_width;
    float viewport_height;
} DungeonRendererConfig;

typedef struct DungeonRenderer {
    Allocator *allocator;
    float total_elapsed_seconds;
    uint32_t rendered_primitive_count;
} DungeonRenderer;

ENGINE_NODISCARD EngineResult dungeon_renderer_init(
    DungeonRenderer *renderer,
    Allocator *allocator);

EngineResult dungeon_renderer_cleanup(
    DungeonRenderer *renderer);

ENGINE_NODISCARD EngineResult dungeon_renderer_draw(
    DungeonRenderer *renderer,
    const DungeonGame *game,
    Debug2DPass *debug_pass,
    float delta_seconds);

ENGINE_NODISCARD uint32_t dungeon_renderer_get_primitive_count(
    const DungeonRenderer *renderer);

#endif
