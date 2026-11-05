#ifndef GAME_FPS_VIEWMODEL_ADS_H
#define GAME_FPS_VIEWMODEL_ADS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_viewmodel_ads_defs.h"
#include "math/vec3.h"

ENGINE_NODISCARD EngineResult fps_viewmodel_ads_offset(
    uint32_t weapon_type,
    float aim_blend,
    bool is_overlay,
    Vec3 base_offset,
    Vec3 sight_socket,
    float scale,
    Vec3 *out_offset);

#endif
