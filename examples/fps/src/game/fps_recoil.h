#ifndef GAME_FPS_RECOIL_H
#define GAME_FPS_RECOIL_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "game/fps_player.h"
#include "game/fps_recoil_defs.h"
#include "game/fps_weapon_settings.h"
#include "math/vec2.h"

typedef struct FpsRecoilState {
    float pitch_degrees;
    float yaw_degrees;
    float current_spread_degrees;
    float burst_idle_timer;
    uint32_t shot_count_in_burst;
} FpsRecoilState;

ENGINE_NODISCARD EngineResult fps_recoil_init(
    FpsRecoilState *state);

ENGINE_NODISCARD EngineResult fps_recoil_reset(
    FpsRecoilState *state);

ENGINE_NODISCARD EngineResult fps_recoil_on_shot(
    FpsRecoilState *state,
    const FpsWeaponProfile *profile,
    uint32_t weapon_type,
    const FpsPlayer *player);

ENGINE_NODISCARD EngineResult fps_recoil_update(
    FpsRecoilState *state,
    const FpsWeaponProfile *profile,
    float delta_time);

float fps_recoil_compute_effective_spread(
    const FpsRecoilState *state,
    const FpsWeaponProfile *profile,
    const FpsPlayer *player);

Vec2 fps_recoil_compute_pellet_spread_offset(
    uint64_t shot_id,
    uint32_t weapon_type,
    uint32_t pellet_index,
    uint32_t pellet_count,
    float effective_spread_rad);

int32_t fps_recoil_crosshair_gap(
    float effective_spread_deg);

#endif
