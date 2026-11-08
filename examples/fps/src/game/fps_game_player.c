#include "game/fps_game_player.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_aim_rules.h"
#include "game/fps_audio_defs.h"
#include "game/fps_build_wall.h"
#include "game/fps_gurney_mobility_defs.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_noise_field.h"

EngineResult fps_game_player_step(FpsGame *game, const FpsGameInput *input, float delta_time, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (fps_gurney_interaction_is_active(&game->interaction.gurney)) {
        game->player.is_sprinting = false;
        game->player.is_moving = false;
        return fps_gurney_interaction_apply_look(&game->interaction.gurney, &game->player,
            input->look_yaw_degrees, input->look_pitch_degrees);
    }
    EngineResult status = fps_player_update_look(&game->player, input->look_yaw_degrees, input->look_pitch_degrees);
    if (game->interaction.is_lying_on_gurney || game->gurney_mobility.mode == FPS_GURNEY_MOBILITY_HIDDEN) {
        game->player.is_sprinting = false;
        game->player.is_moving = false;
        return status;
    }
    uint32_t event = FPS_AUDIO_EVENT_NONE;
    Vec3 previous = game->player.position;
    bool energy_allows_sprint = !game->has_interaction_tuning || fps_energy_can_sprint(&game->energy);
    bool can_sprint = input->sprint && energy_allows_sprint && game->weapons.aim.blend < FPS_AIM_AIMED_THRESHOLD;
    bool jump_requested = input->jump;
    if (game->has_interaction_tuning && jump_requested && game->player.is_grounded && game->player.stance == FPS_STANCE_STAND) {
        bool accepted = false;
        status = fps_energy_consume(&game->energy, &game->interaction_tuning.energy,
            game->interaction_tuning.energy.jump_cost, &accepted);
        jump_requested = accepted;
    }
    game->player.movement_speed_multiplier = game->has_interaction_tuning ?
        fps_energy_speed_multiplier(&game->energy, &game->interaction_tuning.energy) : FPS_F32_ONE;
    if (status == ENGINE_RESULT_OK) {
        status = fps_player_update_movement(&game->player, input->move_forward, input->move_strafe,
            can_sprint, jump_requested, delta_time, &event);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    status = fps_hospital_resolve_movement(&game->hospital, previous, game->player.position,
        FPS_F32_HALF, &game->player.position);
    if (status == ENGINE_RESULT_OK) {
        status = fps_build_wall_resolve_collision(&game->build_walls, game->player.position,
            FPS_F32_HALF, &game->player.position);
    }
    if (status == ENGINE_RESULT_OK && game->player.is_sprinting && event == FPS_AUDIO_EVENT_STEP_WALK) {
        engine_result_ignore(fps_noise_field_add_shot(&game->noise_field, FPS_WEAPON_KNIFE, game->player.position, NULL));
    }
    if (status == ENGINE_RESULT_OK) { status = fps_feedback_emit_audio(feedback, event, game->player.position); }
    return status;
}

EngineResult fps_game_player_step_energy_actions(FpsGame *game, FpsGameInput *input, float delta_time)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (!game->has_interaction_tuning) { return ENGINE_RESULT_OK; }
    if (input->hold_breath) {
        bool accepted = false;
        EngineResult status = fps_energy_consume(&game->energy, &game->interaction_tuning.energy,
            game->interaction_tuning.energy.breath_drain_per_second * delta_time, &accepted);
        if (status != ENGINE_RESULT_OK) { return status; }
        input->hold_breath = accepted;
    }
    if (input->fire && game->weapons.active_slot == FPS_WEAPON_KNIFE && game->weapons.melee.phase == FPS_MELEE_PHASE_IDLE) {
        bool accepted = false;
        EngineResult status = fps_energy_consume(&game->energy, &game->interaction_tuning.energy,
            game->interaction_tuning.energy.melee_cost, &accepted);
        if (status != ENGINE_RESULT_OK) { return status; }
        input->fire = accepted;
    }
    return ENGINE_RESULT_OK;
}
