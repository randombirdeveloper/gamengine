#include "game/fps_aim_rules.h"
#include "core/core_defs.h"

FpsAimRuleAction fps_aim_rules_evaluate(
    const FpsAimRuleContext *context,
    const FpsAimWeaponScope *scope)
{
    if (context == NULL) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->is_dead || context->is_paused || context->is_game_over || context->is_victory) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->slot_switch_active || context->weapon_trick_active || context->melee_active) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->reload_active && (scope == NULL || scope->exit_on_reload)) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->gurney_phase != U32_ZERO) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->hand_interaction_phase != U32_ZERO) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    if (context->is_airborne && scope != NULL && !scope->allow_airborne) {
        return FPS_AIM_RULE_FORCE_EXIT;
    }
    return FPS_AIM_RULE_ALLOW;
}
