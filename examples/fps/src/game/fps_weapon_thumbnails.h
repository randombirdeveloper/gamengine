#ifndef GAME_FPS_WEAPON_THUMBNAILS_H
#define GAME_FPS_WEAPON_THUMBNAILS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_weapon_thumbnails_defs.h"
#include "math/vec4.h"

typedef struct FpsUiRenderer FpsUiRenderer;

ENGINE_NODISCARD EngineResult fps_weapon_thumbnail_draw(
    FpsUiRenderer *r,
    uint32_t weapon_type,
    float cx,
    float cy,
    float scale,
    Vec4 col,
    bool is_active);

#endif
