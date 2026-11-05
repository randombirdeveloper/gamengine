#ifndef GAME_FPS_AIM_RULES_H
#define GAME_FPS_AIM_RULES_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_defs.h"

typedef struct FpsAimRuleContext {
    bool is_dead;
    bool is_paused;
    bool is_game_over;
    bool is_victory;
    uint32_t gurney_phase;
    uint32_t hand_interaction_phase;
    bool weapon_trick_active;
    bool reload_active;
    bool slot_switch_active;
    bool melee_active;
    bool is_airborne;
} FpsAimRuleContext;

typedef enum FpsAimRuleAction {
    FPS_AIM_RULE_ALLOW = 0,
    FPS_AIM_RULE_DENY_ENTER = 1,
    FPS_AIM_RULE_FORCE_EXIT = 2
} FpsAimRuleAction;

FpsAimRuleAction fps_aim_rules_evaluate(
    const FpsAimRuleContext *context,
    const FpsAimWeaponScope *scope);

#endif
