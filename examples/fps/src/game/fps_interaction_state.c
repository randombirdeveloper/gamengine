#include "game/fps_interaction_state.h"
#include "game/fps_interaction_actions.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_game.h"
#include "game/fps_hinged_object.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_training_target.h"
#include "game/fps_weapon_pickups.h"
#include "game/fps_room_light.h"

EngineResult fps_interaction_state_init(FpsInteractionState *state, const FpsInteractionFocusConfig *optional_config)
{
    if (state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsInteractionTuning tuning = {0};
    engine_result_ignore(fps_hand_interaction_init(&state->hand));
    engine_result_ignore(fps_gurney_interaction_init(&state->gurney));
    tuning.hand = state->hand.tuning;
    tuning.gurney = state->gurney.tuning;
    return fps_interaction_state_init_with_tuning(state, optional_config, &tuning);
}

EngineResult fps_interaction_state_init_with_tuning(FpsInteractionState *state, const FpsInteractionFocusConfig *optional_config, const FpsInteractionTuning *tuning)
{
    if (state == NULL || tuning == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsInteractionState zero_state = {0};
    *state = zero_state;
    EngineResult result = fps_hand_interaction_init_with_tuning(&state->hand, &tuning->hand);
    if (engine_result_is_ok(result)) {
        result = fps_gurney_interaction_init_with_tuning(&state->gurney, &tuning->gurney);
    }
    if (engine_result_is_error(result)) { return result; }
    if (optional_config != NULL) {
        if (!isfinite(optional_config->reach_distance) || optional_config->reach_distance <= FPS_F32_ZERO ||
            !isfinite(optional_config->cone_half_angle_degrees) || optional_config->cone_half_angle_degrees <= FPS_F32_ZERO) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        state->config = *optional_config;
        return ENGINE_RESULT_OK;
    }
    return fps_interaction_focus_default_config(&state->config);
}

bool fps_action_arbiter_can_start(const FpsInteractionState *state, const FpsWeaponInventory *weapons, uint32_t requested_hand_action)
{
    if (state == NULL || weapons == NULL || requested_hand_action == FPS_HAND_ACTION_NONE || requested_hand_action >= FPS_HAND_ACTION_COUNT) {
        return false;
    }
    if (state->is_lying_on_gurney) { return (requested_hand_action == FPS_HAND_ACTION_INTERACT); }
    if (state->active_hand_action == FPS_HAND_ACTION_INTERACT) { return false; }
    if (requested_hand_action == FPS_HAND_ACTION_INTERACT) {
        return (weapons->melee.phase != FPS_MELEE_PHASE_WINDUP && weapons->melee.phase != FPS_MELEE_PHASE_ACTIVE);
    }
    return (weapons->melee.phase == FPS_MELEE_PHASE_IDLE);
}

EngineResult fps_action_arbiter_acquire(
    FpsInteractionState *state, FpsWeaponInventory *weapons,
    uint32_t requested_hand_action, float duration, bool *out_granted)
{
    if (state == NULL || weapons == NULL || out_granted == NULL || !isfinite(duration) || duration < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_granted = false;
    if (!fps_action_arbiter_can_start(state, weapons, requested_hand_action)) { return ENGINE_RESULT_OK; }
    if (requested_hand_action == FPS_HAND_ACTION_INTERACT || requested_hand_action == FPS_HAND_ACTION_GURNEY) {
        engine_result_ignore(fps_weapon_cancel_attacks(weapons));
        state->active_hand_action = requested_hand_action;
        state->hand_action_timer = FPS_F32_ZERO;
        state->hand_action_duration = duration;
    } else {
        state->active_hand_action = requested_hand_action;
    }
    *out_granted = true;
    return ENGINE_RESULT_OK;
}

void fps_action_arbiter_cancel_all(FpsInteractionState *state, FpsWeaponInventory *weapons, bool clear_gurney)
{
    if (weapons != NULL) {
        engine_result_ignore(fps_weapon_cancel_attacks(weapons));
        engine_result_ignore(fps_viewmodel_anim_cancel(&weapons->vm_anim));
    }
    if (state == NULL) { return; }
    fps_hand_interaction_cancel(&state->hand);
    state->hand_action_timer = FPS_F32_ZERO;
    state->hand_action_duration = FPS_F32_ZERO;
    state->interact_key_held = false;
    if (clear_gurney) {
        fps_gurney_interaction_release(&state->gurney, NULL, NULL, false);
        state->is_lying_on_gurney = false;
        state->active_hand_action = FPS_HAND_ACTION_NONE;
    } else {
        state->active_hand_action = state->is_lying_on_gurney ? FPS_HAND_ACTION_GURNEY : FPS_HAND_ACTION_NONE;
    }
}

EngineResult fps_interaction_state_step(
    FpsInteractionState *state, FpsGame *game,
    bool interact_input, float delta_time, FpsFeedbackWriter *optional_feedback)
{
    if (state == NULL || game == NULL || !isfinite(delta_time) || delta_time < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->is_paused || game->is_game_over || game->is_victory) {
        if (game->is_game_over) { fps_gurney_interaction_release(&state->gurney, &game->player, &game->hospital, false); }
        fps_action_arbiter_cancel_all(state, &game->weapons, game->is_game_over);
        return ENGINE_RESULT_OK;
    }
    if (state->active_hand_action == FPS_HAND_ACTION_INTERACT) {
        state->hand_action_timer += delta_time;
        if (state->hand_action_timer >= state->hand_action_duration) {
            state->hand_action_timer = FPS_F32_ZERO;
            state->active_hand_action = state->is_lying_on_gurney ? FPS_HAND_ACTION_GURNEY : FPS_HAND_ACTION_NONE;
        }
    } else if (!state->is_lying_on_gurney) {
        if (game->weapons.melee.phase != FPS_MELEE_PHASE_IDLE) {
            state->active_hand_action = FPS_HAND_ACTION_MELEE;
        } else if (game->weapons.active_slot < FPS_WEAPON_COUNT && game->weapons.slots[game->weapons.active_slot].is_reloading) {
            state->active_hand_action = FPS_HAND_ACTION_RELOAD;
        } else {
            state->active_hand_action = FPS_HAND_ACTION_NONE;
        }
    }
    FpsInteractionFocus next_focus = {0};
    EngineResult status = fps_interaction_actions_evaluate(state, game, delta_time, &next_focus);
    if (status != ENGINE_RESULT_OK) { return status; }
    state->current_focus = next_focus;

    bool rising_edge = interact_input && !state->interact_key_held;
    state->interact_key_held = interact_input;
    if (rising_edge && state->current_focus.has_focus) {
        bool valid = false;
        status = fps_interaction_focus_revalidate(&state->config, &game->player, &game->hospital,
            game->monsters, game->monster_count, state->is_lying_on_gurney, state->occupied_gurney_index,
            &state->current_focus, &valid);
        if (status == ENGINE_RESULT_OK && valid && state->current_focus.target_kind == FPS_FOCUS_TARGET_WEAPON_PICKUP) {
            engine_result_ignore(fps_weapon_pickups_revalidate(&game->weapon_pickups, &game->player, &state->current_focus, &valid));
        }
        if (status == ENGINE_RESULT_OK && valid) {
            if (!state->current_focus.is_available) {
                state->last_executed_action = state->current_focus.action_kind;
                state->last_executed_target_kind = state->current_focus.target_kind;
                state->last_executed_target_index = state->current_focus.target_index;
                if (state->current_focus.action_kind == FPS_INTERACT_ACTION_DOOR_LOCKED) {
                    bool accepted = false;
                    engine_result_ignore(fps_hand_interaction_start_door(&state->hand, &game->player, &game->hospital, state->current_focus.target_index, &accepted));
                    if (optional_feedback != NULL) {
                        status = fps_feedback_emit_audio(optional_feedback, FPS_AUDIO_EVENT_EQUIP, game->player.position);
                    }
                }
            } else {
                bool granted = false;
                status = fps_action_arbiter_acquire(state, &game->weapons, FPS_HAND_ACTION_INTERACT, FPS_INTERACT_HAND_DURATION_DEFAULT, &granted);
                if (status == ENGINE_RESULT_OK && granted) {
                    status = fps_interaction_actions_execute(state, game, &state->current_focus, optional_feedback);
                    if (status == ENGINE_RESULT_OK) {
                        status = fps_interaction_actions_evaluate(state, game, FPS_F32_ZERO, &state->current_focus);
                    }
                }
            }
        }
    }
    if (status == ENGINE_RESULT_OK) {
        FpsHingeObstacle obstacles[FPS_HINGE_OBSTACLE_CAPACITY] = {0};
        size_t obs_count = SIZE_ZERO;
        obstacles[obs_count++] = (FpsHingeObstacle){game->player.position, FPS_F32_HALF};
        for (uint32_t m = FPS_U32_ZERO; m < game->monster_count && obs_count < FPS_HINGE_OBSTACLE_CAPACITY; m += FPS_U32_ONE) {
            if (game->monsters[m].is_active && game->monsters[m].ai_state != FPS_AI_STATE_DEAD) {
                obstacles[obs_count++] = (FpsHingeObstacle){game->monsters[m].position, FPS_F32_HALF};
            }
        }
        status = fps_hinged_object_step_hospital(&game->hospital, delta_time, obstacles, obs_count);
    }
    if (status == ENGINE_RESULT_OK) {
        bool still_focused = (state->current_focus.has_focus && state->current_focus.target_index == state->hand.target_index);
        uint32_t hand_audio = FPS_AUDIO_EVENT_NONE;
        status = fps_hand_interaction_step(&state->hand, &game->player, &game->hospital,
            still_focused, game->is_paused, game->is_game_over, delta_time, &hand_audio);
        if (status == ENGINE_RESULT_OK && optional_feedback != NULL && hand_audio != FPS_AUDIO_EVENT_NONE) {
            status = fps_feedback_emit_audio(optional_feedback, hand_audio, game->player.position);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        uint32_t gurney_audio = FPS_AUDIO_EVENT_NONE;
        status = fps_gurney_interaction_step(&state->gurney, &game->player, &game->hospital,
            game->monsters, game->monster_count, game->is_paused, game->is_game_over, delta_time, &gurney_audio);
        state->is_lying_on_gurney = fps_gurney_interaction_is_active(&state->gurney);
        if (!state->is_lying_on_gurney && state->active_hand_action == FPS_HAND_ACTION_GURNEY) {
            state->active_hand_action = FPS_HAND_ACTION_NONE;
        }
        if (status == ENGINE_RESULT_OK && optional_feedback != NULL && gurney_audio != FPS_AUDIO_EVENT_NONE) {
            status = fps_feedback_emit_audio(optional_feedback, gurney_audio, game->player.position);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_interaction_actions_evaluate(state, game, FPS_F32_ZERO, &state->current_focus);
        if (status == ENGINE_RESULT_OK && state->is_lying_on_gurney && state->gurney.exit_blocked) {
            state->current_focus.is_available = false;
            state->current_focus.action_kind = FPS_INTERACT_ACTION_GURNEY_BLOCKED;
            state->current_focus.reason_code = FPS_INTERACT_REASON_EXIT_BLOCKED;
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_interaction_tooltip_format(&state->current_focus, NULL, NULL, &state->tooltip);
    }
    return status;
}
