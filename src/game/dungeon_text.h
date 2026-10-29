#ifndef GAME_DUNGEON_TEXT_H
#define GAME_DUNGEON_TEXT_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_text_defs.h"

typedef struct DungeonFloatingText {
    float x;
    float y;
    uint32_t value;
    uint32_t color;
    float life;
    float max_life;
    bool is_alive;
} DungeonFloatingText;

typedef struct DungeonFloatingTextPool {
    DungeonFloatingText texts[DUNGEON_MAX_FLOATING_TEXTS];
    uint32_t next_index;
} DungeonFloatingTextPool;

ENGINE_NODISCARD EngineResult dungeon_text_init(
    DungeonFloatingTextPool *pool);

ENGINE_NODISCARD EngineResult dungeon_text_spawn(
    DungeonFloatingTextPool *pool,
    float world_x,
    float world_y,
    uint32_t value,
    uint32_t color);

ENGINE_NODISCARD EngineResult dungeon_text_update(
    DungeonFloatingTextPool *pool,
    float delta_seconds);

ENGINE_NODISCARD EngineResult dungeon_text_render(
    const DungeonFloatingTextPool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y);

ENGINE_NODISCARD uint32_t dungeon_text_get_alive_count(
    const DungeonFloatingTextPool *pool);

#endif
