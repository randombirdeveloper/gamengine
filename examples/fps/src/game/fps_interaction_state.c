#include "game/fps_interaction_state.h"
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

static EngineResult execute_focused_action(
    FpsInteractionState *state, FpsGame *game,
    const FpsInteractionFocus *focus, FpsFeedbackWriter *optional_feedback)
{
    uint32_t audio_event = FPS_AUDIO_EVENT_NONE;
    EngineResult status = ENGINE_RESULT_OK;
    if (focus->action_kind == FPS_INTERACT_ACTION_DOOR_OPEN || focus->action_kind == FPS_INTERACT_ACTION_DOOR_CLOSE) {
        bool accepted = false;
        status = fps_hand_interaction_start_door(&state->hand, &game->player, &game->hospital, focus->target_index, &accepted);
        if (status == ENGINE_RESULT_OK && accepted) { audio_event = FPS_AUDIO_EVENT_EQUIP; }
    } else if (focus->action_kind == FPS_INTERACT_ACTION_FRIDGE_OPEN || focus->action_kind == FPS_INTERACT_ACTION_FRIDGE_CLOSE) {
        bool accepted = false;
        status = fps_hand_interaction_start_prop(&state->hand, &game->player, &game->hospital, focus->target_index, &accepted);
        if (status == ENGINE_RESULT_OK && accepted) { audio_event = FPS_AUDIO_EVENT_EQUIP; }
    } else if (focus->action_kind == FPS_INTERACT_ACTION_GURNEY_LIE) {
        bool accepted = false;
        status = fps_gurney_interaction_start_lie(&state->gurney, &game->player, &game->hospital,
            focus->target_index, game->session_generation, &accepted);
        if (status == ENGINE_RESULT_OK && accepted) {
            state->saved_standing_position = state->gurney.saved_standing_position;
            state->saved_stance = state->gurney.saved_stance;
            state->is_lying_on_gurney = true;
            state->occupied_gurney_index = focus->target_index;
            state->occupied_gurney_generation = focus->target_generation;
            state->active_hand_action = FPS_HAND_ACTION_GURNEY;
            audio_event = FPS_AUDIO_EVENT_PRONE;
        }
    } else if (focus->action_kind == FPS_INTERACT_ACTION_GURNEY_STAND || focus->action_kind == FPS_INTERACT_ACTION_GURNEY_BLOCKED) {
        bool accepted = false;
        status = fps_gurney_interaction_request_stand(&state->gurney, &game->player, &game->hospital,
            game->monsters, game->monster_count, &accepted);
        if (status == ENGINE_RESULT_OK && accepted) { audio_event = FPS_AUDIO_EVENT_STEP_WALK; }
    } else if (focus->action_kind == FPS_INTERACT_ACTION_TARGET_RESET) {
        if (focus->target_index >= game->monster_count) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
        FpsMonster *monster = &game->monsters[focus->target_index];
        uint32_t exp_pid = monster->persistent_id != FPS_U32_ZERO ? monster->persistent_id : (FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY + focus->target_index);
        if (monster->role != FPS_MONSTER_ROLE_TRAINING || monster->generation != focus->target_generation || focus->persistent_id != exp_pid) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        status = fps_training_target_reset(monster);
        audio_event = FPS_AUDIO_EVENT_EQUIP;
    } else if (focus->target_kind == FPS_FOCUS_TARGET_WEAPON_PICKUP) {
        uint32_t pickup_result = FPS_PICKUP_RESULT_NONE;
        status = fps_weapon_pickups_interact(&game->weapon_pickups, &game->weapons, focus->target_index, &pickup_result);
        if (status == ENGINE_RESULT_OK && pickup_result == FPS_PICKUP_RESULT_ROCK) {
            game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] += FPS_U32_ONE;
            audio_event = FPS_AUDIO_EVENT_EQUIP;
        } else if (status == ENGINE_RESULT_OK && (pickup_result == FPS_PICKUP_RESULT_UNLOCKED || pickup_result == FPS_PICKUP_RESULT_AMMO)) {
            audio_event = FPS_AUDIO_EVENT_EQUIP;
        }
    }
    if (status == ENGINE_RESULT_OK) {
        state->last_executed_action = focus->action_kind;
        state->last_executed_target_kind = focus->target_kind;
        state->last_executed_target_index = focus->target_index;
        state->execution_count += FPS_U32_ONE;
        if (optional_feedback != NULL && audio_event != FPS_AUDIO_EVENT_NONE) {
            status = fps_feedback_emit_audio(optional_feedback, audio_event, game->player.position);
        }
    }
    return status;
}

static EngineResult evaluate_all_focus(
    const FpsInteractionState *state, const FpsGame *game,
    float delta_time, FpsInteractionFocus *out_focus)
{
    EngineResult status = fps_interaction_focus_evaluate(&state->config, &game->player, &game->hospital,
        game->monsters, game->monster_count, state->is_lying_on_gurney, state->occupied_gurney_index,
        &state->current_focus, delta_time, out_focus);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (!state->is_lying_on_gurney) {
        FpsInteractionFocus pickup_focus = {0};
        if (fps_weapon_pickups_evaluate(&game->weapon_pickups, &game->weapons, &game->player, &game->hospital, &pickup_focus) == ENGINE_RESULT_OK && pickup_focus.has_focus) {
            const FpsWeaponPickup *pickup = &game->weapon_pickups.items[pickup_focus.target_index];
            if (pickup->is_rock && game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] >= FPS_THROWABLE_ROCK_CARRY_CAPACITY) {
                pickup_focus.is_available = false;
                pickup_focus.reason_code = FPS_INTERACT_REASON_OCCUPIED;
            }
            if (!out_focus->has_focus || pickup_focus.score < out_focus->score) {
                *out_focus = pickup_focus;
            }
        }
    }
    return ENGINE_RESULT_OK;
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
    EngineResult status = evaluate_all_focus(state, game, delta_time, &next_focus);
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
                    status = execute_focused_action(state, game, &state->current_focus, optional_feedback);
                    if (status == ENGINE_RESULT_OK) {
                        status = evaluate_all_focus(state, game, FPS_F32_ZERO, &state->current_focus);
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
        status = evaluate_all_focus(state, game, FPS_F32_ZERO, &state->current_focus);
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
