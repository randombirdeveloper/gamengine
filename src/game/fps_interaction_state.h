#ifndef GAME_FPS_INTERACTION_STATE_H
#define GAME_FPS_INTERACTION_STATE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_gurney_interaction.h"
#include "game/fps_hand_interaction.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_interaction_state_defs.h"
#include "game/fps_weapon.h"

struct FpsGame;

typedef struct FpsInteractionState {
    FpsInteractionFocusConfig config;
    FpsInteractionFocus current_focus;
    FpsInteractionTooltip tooltip;
    FpsHandInteraction hand;
    FpsGurneyInteraction gurney;
    uint32_t active_hand_action;
    float hand_action_timer;
    float hand_action_duration;
    bool is_lying_on_gurney;
    uint32_t occupied_gurney_index;
    uint32_t occupied_gurney_generation;
    Vec3 saved_standing_position;
    uint32_t saved_stance;
    bool interact_key_held;
    uint32_t last_executed_action;
    uint32_t last_executed_target_kind;
    uint32_t last_executed_target_index;
    uint32_t execution_count;
} FpsInteractionState;

ENGINE_NODISCARD EngineResult fps_interaction_state_init(
    FpsInteractionState *state,
    const FpsInteractionFocusConfig *optional_config);

ENGINE_NODISCARD EngineResult fps_interaction_state_init_with_tuning(
    FpsInteractionState *state,
    const FpsInteractionFocusConfig *optional_config,
    const FpsInteractionTuning *tuning);

bool fps_action_arbiter_can_start(
    const FpsInteractionState *state,
    const FpsWeaponInventory *weapons,
    uint32_t requested_hand_action);

ENGINE_NODISCARD EngineResult fps_action_arbiter_acquire(
    FpsInteractionState *state,
    FpsWeaponInventory *weapons,
    uint32_t requested_hand_action,
    float duration,
    bool *out_granted);

void fps_action_arbiter_cancel_all(
    FpsInteractionState *state,
    FpsWeaponInventory *weapons,
    bool clear_gurney);

ENGINE_NODISCARD EngineResult fps_interaction_state_step(
    FpsInteractionState *state,
    struct FpsGame *game,
    bool interact_input,
    float delta_time,
    FpsFeedbackWriter *optional_feedback);

#endif
