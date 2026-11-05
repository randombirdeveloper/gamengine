#ifndef GAME_FPS_GURNEY_INTERACTION_H
#define GAME_FPS_GURNEY_INTERACTION_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_gurney_interaction_defs.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_tuning.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsGurneyProfile {
    Vec3 entry_offset;
    Vec3 lying_offset;
    Vec3 exit_offsets[FPS_GURNEY_EXIT_SOCKET_COUNT];
    float look_yaw_deg;
    float max_yaw_delta_deg;
    float min_pitch_deg;
    float max_pitch_deg;
    float approach_duration;
    float lowering_duration;
    float rising_duration;
    float max_reach_distance;
    float exit_probe_radius;
} FpsGurneyProfile;

typedef struct FpsGurneyInteraction {
    FpsGurneyTuning tuning;
    FpsGurneyProfile profile;
    FpsGurneyPhase phase;
    uint32_t gurney_index;
    uint32_t gurney_generation;
    uint32_t occupant_generation;
    uint32_t selected_exit_socket;
    uint32_t saved_stance;
    float saved_eye_height;
    Vec3 saved_standing_position;
    Vec3 transition_start_pos;
    Vec3 transition_target_pos;
    float transition_start_eye;
    float transition_target_eye;
    Quat transition_start_quat;
    Quat transition_target_quat;
    Quat camera_orientation;
    float phase_timer;
    float phase_duration;
    float viewmodel_lower_weight;
    bool exit_blocked;
    FpsInteractReasonCode last_reason;
} FpsGurneyInteraction;

ENGINE_NODISCARD EngineResult fps_gurney_profile_default(
    FpsGurneyProfile *out_profile,
    float gurney_yaw_deg);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_init(
    FpsGurneyInteraction *state);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_init_with_tuning(
    FpsGurneyInteraction *state,
    const FpsGurneyTuning *tuning);

bool fps_gurney_interaction_is_active(
    const FpsGurneyInteraction *state);

bool fps_gurney_interaction_locks_movement(
    const FpsGurneyInteraction *state);

bool fps_gurney_check_exit_clear(
    const FpsHospital *hospital,
    uint32_t gurney_index,
    const FpsMonster *monsters,
    uint32_t monster_count,
    Vec3 candidate_pos,
    float radius);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_start_lie(
    FpsGurneyInteraction *state,
    FpsPlayer *player,
    FpsHospital *hospital,
    uint32_t gurney_index,
    uint32_t occupant_generation,
    bool *out_accepted);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_request_stand(
    FpsGurneyInteraction *state,
    FpsPlayer *player,
    FpsHospital *hospital,
    const FpsMonster *monsters,
    uint32_t monster_count,
    bool *out_accepted);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_apply_look(
    FpsGurneyInteraction *state,
    FpsPlayer *player,
    float delta_yaw_deg,
    float delta_pitch_deg);

ENGINE_NODISCARD EngineResult fps_gurney_interaction_step(
    FpsGurneyInteraction *state,
    FpsPlayer *player,
    FpsHospital *hospital,
    const FpsMonster *monsters,
    uint32_t monster_count,
    bool is_paused,
    bool is_dead,
    float delta_time,
    uint32_t *out_audio_event);

void fps_gurney_interaction_release(
    FpsGurneyInteraction *state,
    FpsPlayer *player,
    FpsHospital *hospital,
    bool restore_player_pose);

#endif
