#ifndef GAME_FPS_HAND_INTERACTION_H
#define GAME_FPS_HAND_INTERACTION_H

#include <stdbool.h>
#include <stdint.h>
#include "animation/two_bone_ik.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_hand_interaction_defs.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_tuning.h"
#include "game/fps_player.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsHandInteraction {
    FpsHandTuning tuning;
    FpsHandInteractionPhase phase;
    FpsHandTargetKind target_kind;
    uint32_t target_index;
    uint32_t target_generation;
    float phase_timer;
    float phase_duration;
    float ik_weight;
    float weapon_lower_weight;
    Vec3 handle_world_target;
    Quat handle_world_rotation;
    TwoBoneIkResult ik_result;
    int32_t chosen_open_direction;
    bool has_active_target;
    bool grasp_latched;
    bool leaf_motion_triggered;
    bool is_locked_probe;
    bool locked_probe_triggered;
} FpsHandInteraction;

ENGINE_NODISCARD EngineResult fps_hand_interaction_init(
    FpsHandInteraction *hand);

ENGINE_NODISCARD EngineResult fps_hand_interaction_init_with_tuning(
    FpsHandInteraction *hand,
    const FpsHandTuning *tuning);

void fps_hand_interaction_cancel(
    FpsHandInteraction *hand);

int32_t fps_hand_interaction_select_open_direction(
    Vec3 player_position,
    Vec3 hinge_parent_position,
    float hinge_parent_yaw_deg);

ENGINE_NODISCARD EngineResult fps_hand_interaction_start_door(
    FpsHandInteraction *hand,
    const FpsPlayer *player,
    FpsHospital *hospital,
    uint32_t door_index,
    bool *out_accepted);

ENGINE_NODISCARD EngineResult fps_hand_interaction_start_prop(
    FpsHandInteraction *hand,
    const FpsPlayer *player,
    FpsHospital *hospital,
    uint32_t prop_index,
    bool *out_accepted);

ENGINE_NODISCARD EngineResult fps_hand_interaction_step(
    FpsHandInteraction *hand,
    const FpsPlayer *player,
    FpsHospital *hospital,
    bool target_still_focused,
    bool is_paused,
    bool is_player_dead,
    float delta_time,
    uint32_t *out_audio_event);

#endif
