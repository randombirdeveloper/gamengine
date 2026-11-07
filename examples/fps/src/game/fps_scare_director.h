#ifndef GAME_FPS_SCARE_DIRECTOR_H
#define GAME_FPS_SCARE_DIRECTOR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_hospital.h"
#include "game/fps_player.h"
#include "game/fps_scare_director_defs.h"
#include "math/vec3.h"

typedef struct FpsGame FpsGame;

typedef struct FpsScareEvent {
    uint32_t scare_kind;
    Vec3 spawn_position;
    float yaw_degrees;
    uint32_t audio_event;
    float flinch_intensity;
    float vignette_intensity;
    bool is_triggered;
} FpsScareEvent;

typedef struct FpsScareDirector {
    uint32_t state;
    float cooldown_timer;
    float arm_timer;
    float flinch_timer;
    float flinch_pitch;
    float flinch_yaw;
    float vignette_alpha;
    uint32_t scare_count;
    uint32_t rng_state;
    bool reduced_scares;
    FpsScareEvent last_event;
} FpsScareDirector;

ENGINE_NODISCARD EngineResult fps_scare_director_init(
    FpsScareDirector *director,
    uint32_t initial_seed,
    bool reduced_scares);

ENGINE_NODISCARD EngineResult fps_scare_director_set_reduced(
    FpsScareDirector *director,
    bool reduced);

ENGINE_NODISCARD EngineResult fps_scare_director_step(
    FpsScareDirector *director,
    FpsGame *game,
    float delta_time,
    FpsFeedbackWriter *feedback);

ENGINE_NODISCARD EngineResult fps_scare_director_compute_behind_position(
    const FpsPlayer *player,
    const FpsHospital *hospital,
    float distance,
    Vec3 *out_position,
    float *out_yaw);

bool fps_scare_director_is_eligible(
    const FpsScareDirector *director,
    const FpsGame *game);

ENGINE_NODISCARD EngineResult fps_scare_director_trigger_manual(
    FpsScareDirector *director,
    FpsGame *game,
    uint32_t scare_kind,
    FpsScareEvent *out_event);

#endif
