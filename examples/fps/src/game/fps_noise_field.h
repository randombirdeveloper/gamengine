#ifndef GAME_FPS_NOISE_FIELD_H
#define GAME_FPS_NOISE_FIELD_H

#include "core/engine_result.h"
#include "game/fps_noise_field_defs.h"

ENGINE_NODISCARD EngineResult fps_noise_field_init(
    FpsNoiseField *field);

ENGINE_NODISCARD EngineResult fps_noise_field_add_shot(
    FpsNoiseField *field,
    uint32_t weapon_slot,
    Vec3 origin,
    bool *out_triggered_frenzy);

ENGINE_NODISCARD EngineResult fps_noise_field_update(
    FpsNoiseField *field,
    float delta_time);

bool fps_noise_field_is_frenzy(
    const FpsNoiseField *field);

float fps_noise_field_get_loudness(
    const FpsNoiseField *field);

Vec3 fps_noise_field_get_last_origin(
    const FpsNoiseField *field);

#endif
