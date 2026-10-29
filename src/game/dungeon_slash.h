#ifndef GAME_DUNGEON_SLASH_H
#define GAME_DUNGEON_SLASH_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_slash_defs.h"

ENGINE_NODISCARD EngineResult dungeon_slash_render(
    uint32_t *pixels,
    uint32_t fb_width,
    uint32_t fb_height,
    float player_x,
    float player_y,
    float cam_x,
    float cam_y,
    uint32_t facing_direction,
    uint32_t weapon_tier,
    uint32_t combo_step,
    float swing_timer,
    float swing_duration,
    uint32_t enchant_glow);

#endif
