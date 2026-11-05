#ifndef GAME_FPS_THROWABLE_TUNING_H
#define GAME_FPS_THROWABLE_TUNING_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_throwable_tuning_defs.h"
#include "game/fps_throwables_defs.h"

typedef struct FpsThrowableKindTuning {
    float throw_speed;
    float upward_speed;
    float fuse_seconds;
} FpsThrowableKindTuning;

typedef struct FpsThrowableFlashTuning {
    float occluded_factor;
    float facing_weight;
    float monster_blind_seconds;
    float monster_blind_speed_factor;
    float monster_blind_min_falloff;
} FpsThrowableFlashTuning;

typedef struct FpsThrowableFeedbackTuning {
    float grenade_light_radius;
    float grenade_light_seconds;
    float grenade_shake_amplitude_degrees;
    float grenade_shake_seconds;
    float grenade_shake_radius;
    float flash_light_radius;
    float flash_sphere_seconds;
    float audible_radius;
    uint32_t grenade_particle_count;
} FpsThrowableFeedbackTuning;

typedef struct FpsThrowableTuning {
    float gravity;
    float drag;
    float bounce;
    float floor_y;
    FpsThrowableKindTuning kinds[FPS_THROWABLE_KIND_COUNT];
    float grenade_radius;
    float flash_radius;
    float flash_seconds;
    float model_scale;
    uint32_t grenade_damage;
    uint32_t initial_grenades;
    uint32_t initial_flashes;
    FpsThrowableFlashTuning flash;
    FpsThrowableFeedbackTuning feedback;
} FpsThrowableTuning;

ENGINE_NODISCARD EngineResult fps_throwable_tuning_travel_bound(
    const FpsThrowableTuning *tuning,
    uint32_t kind,
    float *out_distance);

ENGINE_NODISCARD EngineResult fps_throwable_tuning_validate(
    const FpsThrowableTuning *tuning);

#endif
