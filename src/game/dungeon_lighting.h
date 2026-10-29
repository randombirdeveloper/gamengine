#ifndef GAME_DUNGEON_LIGHTING_H
#define GAME_DUNGEON_LIGHTING_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_lighting_defs.h"

ENGINE_NODISCARD EngineResult dungeon_lighting_apply(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    int32_t torch_screen_x,
    int32_t torch_screen_y,
    float inner_radius,
    float outer_radius,
    float ambient_level);

#endif
