#include "game/fps_gurney_mobility.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_audio_defs.h"
#include "game/fps_build_wall.h"
#include "game/fps_energy.h"
#include "game/fps_game.h"
#include "game/fps_gurney_geometry.h"
#include "game/fps_gurney_mobility_defs.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_interaction_actions.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings_defs.h"
#include "game/fps_scene_bindings.h"
#include "math/scalar_ops.h"

static bool target_valid(const FpsGurneyMobility *state, const FpsGame *game)
{
    if (state->target_index >= game->hospital.prop_instance_count) { return false; }
    const FpsHospitalPropInstance *prop = &game->hospital.prop_instances[state->target_index];
    return !prop->is_despawned && !prop->is_occupied && prop->generation == state->target_generation &&
        (prop->model_kind == FPS_HOSPITAL_PROP_GURNEY || prop->role_id == FPS_INTERACTABLE_ROLE_GURNEY);
}

static Vec3 forward_from_yaw(float yaw_degrees)
{
    float yaw = math_deg_to_rad_f32(yaw_degrees);
    return vec3_create(sinf(yaw), FPS_F32_ZERO, cosf(yaw));
}

static Vec3 direction_or(Vec3 value, Vec3 fallback)
{
    float length = vec3_length(value);
    return length > FPS_F32_ZERO ? vec3_scale(value, FPS_F32_ONE / length) : fallback;
}

static void publish_sound(FpsGurneyMobility *state, const FpsGurneyMobilityTuning *tuning, Vec3 origin, bool impact)
{
    state->sound_kind = impact ? FPS_GURNEY_MOBILITY_SOUND_IMPACT : FPS_GURNEY_MOBILITY_SOUND_WHEELS;
    state->sound_origin = origin;
    state->sound_radius = impact ? tuning->impact_sound_radius : tuning->wheel_sound_radius;
    state->sound_seconds = tuning->sound_seconds;
}

static EngineResult move_prop(FpsGurneyMobility *state, FpsGame *game, Vec3 desired, bool impact)
{
    FpsHospitalPropInstance *prop = &game->hospital.prop_instances[state->target_index];
    Vec3 corrected = {0};
    bool blocked = false;
    EngineResult status = fps_gurney_geometry_resolve_movement(&game->hospital, state->target_index,
        &game->interaction_tuning.gurney_mobility.geometry, desired, &corrected, &blocked);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 before = prop->position;
    prop->position = corrected;
    prop->is_moving = vec3_distance(before, corrected) > FPS_F32_ZERO;
    if (prop->is_moving) {
        uint32_t room_index = prop->room_index;
        if (fps_hospital_get_room_by_position(&game->hospital, corrected, &room_index) == ENGINE_RESULT_OK) { prop->room_index = room_index; }
        game->hospital.nav_revision += FPS_U32_ONE;
        publish_sound(state, &game->interaction_tuning.gurney_mobility, corrected, impact || blocked);
    }
    if (blocked) { state->velocity = vec3_zero(); }
    return ENGINE_RESULT_OK;
}

static void affect_monsters(FpsGurneyMobility *state, FpsGame *game)
{
    const FpsGurneyMobilityTuning *tuning = &game->interaction_tuning.gurney_mobility;
    const Vec3 origin = game->hospital.prop_instances[state->target_index].position;
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        FpsMonster *monster = &game->monsters[index];
        if (!monster->is_active || vec3_distance(monster->position, origin) > tuning->impact_distance) { continue; }
        monster->perception.investigate_pos = origin;
        monster->perception.memory_timer = game->interaction_tuning.tactical.search_seconds;
        monster->perception.state = FPS_AI_STATE_INVESTIGATE;
        if (monster->monster_kind < FPS_MONSTER_TANK) {
            Vec3 away = direction_or(vec3_sub(monster->position, origin), forward_from_yaw(monster->yaw_degrees));
            monster->position = vec3_add(monster->position, vec3_scale(away, tuning->impact_distance));
            monster->ai_state = FPS_AI_STATE_HURT;
        }
    }
}

static EngineResult enter_hidden(FpsGurneyMobility *state, FpsGame *game)
{
    FpsHospitalPropInstance *prop = &game->hospital.prop_instances[state->target_index];
    Vec3 hide_position = {0};
    EngineResult status = fps_gurney_geometry_hide_position(prop,
        &game->interaction_tuning.gurney_mobility.geometry, &hide_position);
    if (status != ENGINE_RESULT_OK) { return status; }
    state->saved_player_position = game->player.position;
    state->saved_eye_height = game->player.current_eye_height;
    state->saved_stance = game->player.stance;
    state->mode = FPS_GURNEY_MOBILITY_HIDDEN;
    game->player.position = hide_position;
    game->player.current_eye_height = game->interaction_tuning.gurney_mobility.hide_eye_height;
    game->player.target_eye_height = game->player.current_eye_height;
    game->player.noise_radius = FPS_F32_ZERO;
    return ENGINE_RESULT_OK;
}

static void exit_hidden(FpsGurneyMobility *state, FpsGame *game)
{
    Vec3 corrected = state->saved_player_position;
    engine_result_ignore(fps_hospital_resolve_movement(&game->hospital, game->player.position,
        corrected, FPS_F32_HALF, &corrected));
    game->player.position = corrected;
    game->player.stance = state->saved_stance;
    game->player.current_eye_height = state->saved_eye_height;
    game->player.target_eye_height = state->saved_eye_height;
    state->mode = FPS_GURNEY_MOBILITY_NONE;
}

static EngineResult handle_grabbed(FpsGurneyMobility *state, FpsGame *game, FpsGameInput *input, float delta_time)
{
    if (!target_valid(state, game)) { state->mode = FPS_GURNEY_MOBILITY_NONE; return ENGINE_RESULT_OK; }
    const FpsGurneyMobilityTuning *tuning = &game->interaction_tuning.gurney_mobility;
    FpsHospitalPropInstance *prop = &game->hospital.prop_instances[state->target_index];
    Vec3 forward = forward_from_yaw(game->player.yaw_degrees);
    if (input->fire && !state->fire_previous) {
        bool accepted = false;
        EngineResult status = fps_energy_consume(&game->energy, &game->interaction_tuning.energy,
            game->interaction_tuning.energy.shove_cost, &accepted);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (accepted) { state->velocity = vec3_scale(forward, tuning->shove_speed); state->mode = FPS_GURNEY_MOBILITY_ROLLING; }
    } else if (!input->interact) {
        prop->is_moving = false;
        state->mode = FPS_GURNEY_MOBILITY_ROLLING;
    } else {
        float drive = (fabsf(input->move_forward) > FPS_F32_ZERO) ? input->move_forward :
            ((fabsf(input->move_strafe) > FPS_F32_ZERO) ? FPS_F32_ZERO : FPS_F32_ONE);
        float speed = drive >= FPS_F32_ZERO ? tuning->push_speed : tuning->pull_speed;
        bool fast = input->sprint && drive > FPS_F32_ZERO && fps_energy_can_sprint(&game->energy);
        if (fast) { speed = tuning->fast_push_speed; }
        float turn = input->move_strafe * tuning->turn_degrees_per_second * delta_time;
        bool rotated = false;
        EngineResult status = ENGINE_RESULT_OK;
        if (fabsf(turn) > FPS_F32_ZERO) {
            status = fps_gurney_geometry_try_rotate(&game->hospital, state->target_index,
                &tuning->geometry, turn, &rotated);
            if (status != ENGINE_RESULT_OK) { return status; }
            if (rotated) { game->hospital.nav_revision += FPS_U32_ONE; }
        }
        Vec3 before_pos = prop->position;
        Vec3 desired = vec3_add(prop->position, vec3_scale(forward, drive * speed * delta_time));
        status = move_prop(state, game, desired, false);
        if (status != ENGINE_RESULT_OK) { return status; }
        Vec3 actual_delta = vec3_sub(prop->position, before_pos);
        if (vec3_length(actual_delta) > FPS_F32_ZERO) {
            Vec3 player_desired = vec3_add(game->player.position, actual_delta);
            engine_result_ignore(fps_hospital_resolve_movement(&game->hospital, game->player.position,
                player_desired, FPS_F32_HALF, &game->player.position));
        }
        float drain = fast ? game->interaction_tuning.energy.fast_push_drain_per_second : game->interaction_tuning.energy.push_drain_per_second;
        if (prop->is_moving || rotated) {
            bool accepted = false;
            engine_result_ignore(fps_energy_consume(&game->energy, &game->interaction_tuning.energy, drain * delta_time, &accepted));
        }
    }
    state->fire_previous = input->fire;
    return ENGINE_RESULT_OK;
}

static EngineResult handle_pending(FpsGurneyMobility *state, FpsGame *game, FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (!target_valid(state, game)) { state->mode = FPS_GURNEY_MOBILITY_NONE; return ENGINE_RESULT_OK; }
    if (input->interact) {
        state->hold_seconds += delta_time;
        if (state->hold_seconds >= game->interaction_tuning.gurney_mobility.grab_hold_seconds) {
            state->mode = FPS_GURNEY_MOBILITY_GRABBED;
            state->fire_previous = input->fire;
            if (feedback != NULL) {
                engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_EQUIP, game->player.position));
            }
            return handle_grabbed(state, game, input, delta_time);
        }
        return ENGINE_RESULT_OK;
    }
    if (game->player.stance == FPS_STANCE_CROUCH || game->player.stance == FPS_STANCE_PRONE) {
        return enter_hidden(state, game);
    }
    FpsInteractionFocus focus = game->interaction.current_focus;
    focus.has_focus = true;
    focus.is_available = true;
    focus.target_kind = FPS_FOCUS_TARGET_GURNEY;
    focus.target_index = state->target_index;
    focus.target_generation = state->target_generation;
    focus.persistent_id = FPS_PERSISTENT_ID_PROP_BASE + state->target_index;
    focus.action_kind = FPS_INTERACT_ACTION_GURNEY_LIE;
    state->mode = FPS_GURNEY_MOBILITY_NONE;
    return fps_interaction_actions_execute(&game->interaction, game, &focus, feedback);
}

static EngineResult handle_rolling(FpsGurneyMobility *state, FpsGame *game, float delta_time)
{
    if (!target_valid(state, game)) { state->mode = FPS_GURNEY_MOBILITY_NONE; return ENGINE_RESULT_OK; }
    float speed = vec3_length(state->velocity);
    if (speed <= FPS_F32_ZERO) {
        game->hospital.prop_instances[state->target_index].is_moving = false;
        state->velocity = vec3_zero();
        state->mode = FPS_GURNEY_MOBILITY_NONE;
        return ENGINE_RESULT_OK;
    }
    Vec3 desired = vec3_add(game->hospital.prop_instances[state->target_index].position, vec3_scale(state->velocity, delta_time));
    EngineResult status = move_prop(state, game, desired, true);
    if (status != ENGINE_RESULT_OK) { return status; }
    affect_monsters(state, game);
    speed = math_max_f32(speed - game->interaction_tuning.gurney_mobility.rolling_deceleration * delta_time, FPS_F32_ZERO);
    state->velocity = speed > FPS_F32_ZERO ? vec3_scale(vec3_normalize(state->velocity), speed) : vec3_zero();
    return ENGINE_RESULT_OK;
}

EngineResult fps_gurney_mobility_init(FpsGurneyMobility *state)
{
    if (state == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *state = (FpsGurneyMobility)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

bool fps_gurney_mobility_blocks_actions(const FpsGurneyMobility *state)
{
    return state != NULL && (state->mode == FPS_GURNEY_MOBILITY_GRABBED || state->mode == FPS_GURNEY_MOBILITY_HIDDEN);
}

EngineResult fps_gurney_mobility_step(FpsGurneyMobility *state, FpsGame *game, FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (state == NULL || game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (state->sound_seconds > FPS_F32_ZERO) { state->sound_seconds = math_max_f32(state->sound_seconds - delta_time, FPS_F32_ZERO); }
    bool press = input->interact && !state->interact_previous;
    bool exited_hidden = state->mode == FPS_GURNEY_MOBILITY_HIDDEN && press;
    if (exited_hidden) { exit_hidden(state, game); }
    if (!exited_hidden && state->mode == FPS_GURNEY_MOBILITY_HIDDEN && target_valid(state, game)) {
        engine_result_ignore(fps_gurney_geometry_hide_position(
            &game->hospital.prop_instances[state->target_index],
            &game->interaction_tuning.gurney_mobility.geometry,
            &game->player.position));
        game->player.current_eye_height = game->interaction_tuning.gurney_mobility.hide_eye_height;
        game->player.target_eye_height = game->player.current_eye_height;
    }
    if (!exited_hidden && state->mode == FPS_GURNEY_MOBILITY_NONE && press && game->interaction.current_focus.has_focus &&
        game->interaction.current_focus.target_kind == FPS_FOCUS_TARGET_GURNEY &&
        game->interaction.gurney.phase == FPS_GURNEY_PHASE_STANDING) {
        state->mode = FPS_GURNEY_MOBILITY_PENDING;
        state->target_index = game->interaction.current_focus.target_index;
        state->target_generation = game->interaction.current_focus.target_generation;
        state->hold_seconds = FPS_F32_ZERO;
    }
    EngineResult status = ENGINE_RESULT_OK;
    if (state->mode == FPS_GURNEY_MOBILITY_PENDING) { status = handle_pending(state, game, input, delta_time, feedback); }
    else if (state->mode == FPS_GURNEY_MOBILITY_GRABBED) { status = handle_grabbed(state, game, input, delta_time); }
    else if (state->mode == FPS_GURNEY_MOBILITY_ROLLING) { status = handle_rolling(state, game, delta_time); }
    if (!input->interact || state->mode != FPS_GURNEY_MOBILITY_NONE || exited_hidden ||
        game->interaction.gurney.phase != FPS_GURNEY_PHASE_STANDING || game->interaction.current_focus.has_focus) {
        state->interact_previous = input->interact;
    }
    if (state->mode != FPS_GURNEY_MOBILITY_NONE || press) { input->interact = false; }
    if (fps_gurney_mobility_blocks_actions(state)) {
        input->move_forward = FPS_F32_ZERO; input->move_strafe = FPS_F32_ZERO; input->sprint = false; input->jump = false;
        input->fire = false; input->reload = false; input->aim_held = false; input->throw_grenade = false; input->throw_flash = false; input->throw_smoke = false;
    }
    return status;
}
