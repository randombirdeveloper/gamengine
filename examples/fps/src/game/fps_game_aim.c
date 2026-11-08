#include "game/fps_game_aim.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_aim_rules.h"
#include "game/fps_aim.h"
#include "game/fps_scope_sway.h"

EngineResult fps_game_aim_step(FpsGame *game, const FpsGameInput *input, float delta_time, bool hand_busy, FpsFeedbackWriter *feedback)
{
    if (game == NULL || input == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsAimWeaponScope scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
    engine_result_ignore(fps_aim_get_default_weapon_scope(game->weapons.active_slot, &scope));
    bool trick_playing = (game->weapons.vm_anim.is_playing && game->weapons.vm_anim.state == FPS_VM_ANIM_STATE_TRICK);
    FpsAimRuleContext actx = {
        .is_dead = (game->player.health == U32_ZERO),
        .is_paused = game->is_paused,
        .is_game_over = game->is_game_over,
        .is_victory = game->is_victory,
        .gurney_phase = game->interaction.gurney.phase,
        .hand_interaction_phase = game->interaction.active_hand_action,
        .weapon_trick_active = trick_playing,
        .reload_active = game->weapons.slots[game->weapons.active_slot].is_reloading,
        .slot_switch_active = false,
        .melee_active = (game->weapons.melee.phase != FPS_MELEE_PHASE_IDLE),
        .is_airborne = !game->player.is_grounded
    };
    FpsAimRuleAction rule_act = fps_aim_rules_evaluate(&actx, &scope);
    bool force_exit = (rule_act == FPS_AIM_RULE_FORCE_EXIT) || hand_busy;
    bool deny_enter = (rule_act != FPS_AIM_RULE_ALLOW) || hand_busy;
    FpsAimInput aim_in = {
        .aim_held = input->aim_held,
        .aim_pressed = input->aim_pressed_edge,
        .zoom_step = input->zoom_step,
        .zoom_cycle = input->zoom_cycle_edge,
        .hold_breath = input->hold_breath
    };
    FpsAimPhase prev_phase = game->weapons.aim.phase;
    engine_result_ignore(fps_aim_update(&game->weapons.aim, &aim_in, &scope, &game->aim_settings, game->weapons.active_slot, force_exit, deny_enter, delta_time));
    if (prev_phase != game->weapons.aim.phase) {
        if (game->weapons.aim.phase == FPS_AIM_PHASE_ENTERING && scope.overlay) {
            engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_SCOPE_IN, game->player.position));
        } else if (game->weapons.aim.phase == FPS_AIM_PHASE_EXITING && scope.overlay) {
            engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_SCOPE_OUT, game->player.position));
        }
    }
    FpsScopeSwayInput sway_in = {
        .aim_active = (game->weapons.aim.blend > FLOAT_ZERO),
        .breath_enabled = (game->weapons.active_slot == FPS_WEAPON_SNIPER),
        .hold_breath_down = input->hold_breath,
        .stance = game->player.stance,
        .is_moving = game->player.is_moving,
        .blend = game->weapons.aim.blend,
        .base_sway_degrees = (game->weapons.active_slot == FPS_WEAPON_SNIPER) ? FPS_SWAY_SNIPER_BASE_DEG : FLOAT_ZERO,
        .elapsed_seconds = game->elapsed_seconds,
        .delta_time = delta_time
    };
    FpsScopeSwayOutput sway_out = (FpsScopeSwayOutput)CORE_ZERO_INIT;
    engine_result_ignore(fps_scope_sway_update(&game->weapons.sway, &sway_in, &sway_out));
    if (sway_out.event_breath_in) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_BREATH_IN, game->player.position));
    }
    if (sway_out.event_breath_out) {
        engine_result_ignore(fps_feedback_emit_audio(feedback, FPS_AUDIO_EVENT_BREATH_OUT, game->player.position));
    }
    return ENGINE_RESULT_OK;
}
