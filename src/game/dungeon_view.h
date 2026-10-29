#ifndef GAME_DUNGEON_VIEW_H
#define GAME_DUNGEON_VIEW_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_game.h"
#include "game/dungeon_view_defs.h"
#include "memory/allocator.h"
#include "platform/platform_window.h"

typedef struct DungeonView DungeonView;

ENGINE_NODISCARD EngineResult dungeon_view_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    DungeonView **out_view);

EngineResult dungeon_view_destroy(
    DungeonView *view);

ENGINE_NODISCARD EngineResult dungeon_view_render(
    DungeonView *view,
    const DungeonGame *game,
    PlatformWindow *window,
    float delta_seconds);

ENGINE_NODISCARD const uint32_t *dungeon_view_get_pixel_buffer(
    const DungeonView *view);

ENGINE_NODISCARD uint32_t *dungeon_view_get_pixels_mut(
    DungeonView *view);

ENGINE_NODISCARD uint32_t dungeon_view_get_width(
    const DungeonView *view);

ENGINE_NODISCARD uint32_t dungeon_view_get_height(
    const DungeonView *view);

#endif
