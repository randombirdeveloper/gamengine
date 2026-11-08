#include "game/fps_interaction_actions.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_game.h"
#include "game/fps_gurney_mobility_defs.h"
#include "game/fps_hinged_object.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_training_target.h"
#include "game/fps_weapon_pickups.h"
#include "game/fps_room_light.h"
#include "game/fps_surface_query.h"

EngineResult fps_interaction_actions_execute(
    FpsInteractionState *state, FpsGame *game,
    const FpsInteractionFocus *focus, FpsFeedbackWriter *optional_feedback)
{
    if (state == NULL || game == NULL || focus == NULL || !focus->has_focus) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t audio_event = FPS_AUDIO_EVENT_NONE;
    EngineResult status = ENGINE_RESULT_OK;
    if (focus->action_kind == FPS_INTERACT_ACTION_LIGHT_TOGGLE) {
        status = fps_room_light_toggle(&game->room_lights, focus->target_index, NULL);
        audio_event = FPS_AUDIO_EVENT_EQUIP;
    } else if (focus->action_kind == FPS_INTERACT_ACTION_DOOR_OPEN || focus->action_kind == FPS_INTERACT_ACTION_DOOR_CLOSE) {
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
            FpsPhysicalObjectDesc obj_desc = {
                .position = game->player.position,
                .rotation = quat_identity(),
                .local_bounds = aabb3_from_center_extents(vec3_zero(), vec3_create(FPS_F32_HALF, FPS_F32_HALF, FPS_F32_HALF)),
                .mass = FPS_CARRY_DEFAULT_MASS,
                .kinetic_damage_factor = FPS_CARRY_DEFAULT_KINETIC_FACTOR
            };
            uint32_t obj_id = FPS_U32_ZERO;
            if (fps_physical_carrying_register(&game->physical_carrying, &obj_desc, &obj_id) == ENGINE_RESULT_OK) {
                engine_result_ignore(fps_physical_carrying_focus(&game->physical_carrying, obj_id, FPS_U32_ONE));
                engine_result_ignore(fps_physical_carrying_start_pickup(&game->physical_carrying, obj_id, FPS_U32_ONE, FPS_CARRY_DEFAULT_PICKUP_TIME));
            }
            engine_result_ignore(fps_tutorial_trigger_fact(&game->progression.tutorials, FPS_TUTORIAL_FACT_CUBE_THROW));
            audio_event = FPS_AUDIO_EVENT_EQUIP;
        } else if (status == ENGINE_RESULT_OK && (pickup_result == FPS_PICKUP_RESULT_UNLOCKED || pickup_result == FPS_PICKUP_RESULT_AMMO)) {
            engine_result_ignore(fps_tutorial_trigger_fact(&game->progression.tutorials, FPS_TUTORIAL_FACT_PICKUP_WEAPON));
            audio_event = FPS_AUDIO_EVENT_EQUIP;
        }
    }
    if (status == ENGINE_RESULT_OK) {
        engine_result_ignore(fps_objective_manager_notify_event(
            &game->progression.objectives, FPS_OBJECTIVE_TYPE_INTERACT_ENTITY, (uint64_t)FPS_U32_ZERO, FPS_U32_ONE));
        if (focus->target_kind != FPS_FOCUS_TARGET_WEAPON_PICKUP) {
            engine_result_ignore(fps_tutorial_trigger_fact(&game->progression.tutorials, FPS_TUTORIAL_FACT_INTERACT));
        }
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

EngineResult fps_interaction_actions_evaluate(
    const FpsInteractionState *state, const FpsGame *game,
    float delta_time, FpsInteractionFocus *out_focus)
{
    if (state == NULL || game == NULL || out_focus == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    bool gurney_occupied = state->is_lying_on_gurney || game->gurney_mobility.mode == FPS_GURNEY_MOBILITY_HIDDEN;
    uint32_t occupied_index = state->is_lying_on_gurney ? state->occupied_gurney_index : game->gurney_mobility.target_index;
    EngineResult status = fps_interaction_focus_evaluate(&state->config, &game->player, &game->hospital,
        game->monsters, game->monster_count, gurney_occupied, occupied_index,
        &state->current_focus, delta_time, out_focus);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (game->gurney_mobility.mode == FPS_GURNEY_MOBILITY_GRABBED &&
        game->gurney_mobility.target_index < game->hospital.prop_instance_count &&
        !game->hospital.prop_instances[game->gurney_mobility.target_index].is_despawned) {
        const FpsHospitalPropInstance *prop = &game->hospital.prop_instances[game->gurney_mobility.target_index];
        *out_focus = (FpsInteractionFocus){
            .has_focus = true,
            .is_available = true,
            .target_kind = FPS_FOCUS_TARGET_GURNEY,
            .target_index = game->gurney_mobility.target_index,
            .target_generation = prop->generation > FPS_U32_ZERO ? prop->generation : FPS_U32_ONE,
            .persistent_id = prop->persistent_id != FPS_U32_ZERO ? prop->persistent_id : (FPS_PERSISTENT_ID_PROP_BASE + game->gurney_mobility.target_index),
            .action_kind = FPS_INTERACT_ACTION_GURNEY_LIE,
            .target_point = prop->position
        };
        return ENGINE_RESULT_OK;
    }
    if (!gurney_occupied) {
        FpsInteractionFocus light_focus = {0};
        status = fps_room_light_evaluate_focus(&game->room_lights, &state->config, &game->player, &light_focus);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (light_focus.has_focus && (!out_focus->has_focus || light_focus.score < out_focus->score)) {
            Vec3 eye = game->player.position;
            eye.y += game->player.current_eye_height;
            FpsSurfaceHit hit = {0};
            Ray3 ray = ray3_create(eye, vec3_sub(light_focus.target_point, eye));
            status = fps_surface_query_ray(&game->hospital, ray, light_focus.distance, &hit);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (!hit.hit || hit.distance >= light_focus.distance - FPS_ROOM_LIGHT_EPSILON) { *out_focus = light_focus; }
        }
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

