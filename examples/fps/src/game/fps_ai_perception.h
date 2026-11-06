#ifndef GAME_FPS_AI_PERCEPTION_H
#define GAME_FPS_AI_PERCEPTION_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_ai_perception_defs.h"
#include "math/vec3.h"

typedef struct FpsAiPerceptionTuning {
    float horizontal_fov_deg;
    float vertical_fov_deg;
    float sight_range;
    float hearing_range;
    float wall_sound_damping;
    float memory_duration_sec;
    float attack_range;
    float retreat_health_threshold;
    float stagger_duration_sec;
} FpsAiPerceptionTuning;

typedef struct FpsAiStimulus {
    Vec3 sound_origin;
    float sound_loudness;
    uint32_t wall_obstructions;
    bool sound_active;
} FpsAiStimulus;

typedef struct FpsAiPerceptionAgent {
    uint32_t agent_id;
    uint32_t state;
    Vec3 eye_position;
    Vec3 forward_dir;
    float current_health_ratio;
    bool is_sleeping;
    bool has_line_of_sight;
    Vec3 last_seen_target_pos;
    float memory_timer;
    Vec3 investigate_pos;
    float state_timer;
    bool is_in_dark;
    bool is_frenzy;
    FpsAiPerceptionTuning tuning;
} FpsAiPerceptionAgent;

typedef bool (*FpsAiRaycastOccludedFn)(Vec3 from, Vec3 to, void *user_context);

ENGINE_NODISCARD EngineResult fps_ai_perception_init(
    FpsAiPerceptionAgent *agent,
    uint32_t agent_id);

ENGINE_NODISCARD EngineResult fps_ai_perception_init_with_tuning(
    FpsAiPerceptionAgent *agent,
    uint32_t agent_id,
    const FpsAiPerceptionTuning *tuning);

ENGINE_NODISCARD EngineResult fps_ai_perception_set_sleep(
    FpsAiPerceptionAgent *agent,
    bool is_sleeping);

ENGINE_NODISCARD EngineResult fps_ai_perception_submit_sound(
    FpsAiPerceptionAgent *agent,
    const FpsAiStimulus *stimulus);

ENGINE_NODISCARD EngineResult fps_ai_perception_update(
    FpsAiPerceptionAgent *agent,
    Vec3 target_pos,
    float delta_time,
    FpsAiRaycastOccludedFn raycast_fn,
    void *user_context);

ENGINE_NODISCARD EngineResult fps_ai_perception_apply_damage(
    FpsAiPerceptionAgent *agent,
    float damage_ratio);

ENGINE_NODISCARD EngineResult fps_ai_perception_set_darkness(
    FpsAiPerceptionAgent *agent,
    bool is_in_dark);

ENGINE_NODISCARD EngineResult fps_ai_perception_set_frenzy(
    FpsAiPerceptionAgent *agent,
    bool is_frenzy);

bool fps_ai_perception_is_frenzy(
    const FpsAiPerceptionAgent *agent);

float fps_ai_perception_get_speed_multiplier(
    const FpsAiPerceptionAgent *agent);

float fps_ai_perception_get_damage_multiplier(
    const FpsAiPerceptionAgent *agent);

uint32_t fps_ai_perception_get_state(
    const FpsAiPerceptionAgent *agent);

#endif
