#ifndef GAME_FPS_INTERACTION_FOCUS_H
#define GAME_FPS_INTERACTION_FOCUS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "i18n/i18n_context.h"
#include "input/input_action_map.h"
#include "math/vec3.h"

typedef struct FpsInteractionFocusConfig {
    float reach_distance;
    float cone_half_angle_degrees;
    float hysteresis_margin;
    float linger_seconds;
} FpsInteractionFocusConfig;

typedef struct FpsInteractionFocus {
    bool has_focus;
    uint32_t target_kind;
    uint32_t target_index;
    uint32_t target_generation;
    uint32_t persistent_id;
    uint32_t action_kind;
    uint32_t reason_code;
    uint32_t socket_id;
    bool is_available;
    Vec3 target_point;
    float distance;
    float score;
    float linger_timer;
} FpsInteractionFocus;

typedef struct FpsInteractionTooltip {
    bool is_visible;
    bool is_available;
    uint32_t action_kind;
    uint32_t target_kind;
    uint32_t target_index;
    char key_label[FPS_INTERACT_KEY_CAP];
    char action_label[FPS_INTERACT_ACTION_CAP];
    char text[FPS_INTERACT_TOOLTIP_CAP];
} FpsInteractionTooltip;

ENGINE_NODISCARD EngineResult fps_interaction_focus_default_config(
    FpsInteractionFocusConfig *out_config);

ENGINE_NODISCARD EngineResult fps_interaction_focus_evaluate(
    const FpsInteractionFocusConfig *config,
    const FpsPlayer *player,
    const FpsHospital *hospital,
    const FpsMonster *monsters,
    uint32_t monster_count,
    bool is_lying_on_gurney,
    uint32_t occupied_gurney_index,
    const FpsInteractionFocus *previous_focus,
    float delta_time,
    FpsInteractionFocus *out_focus);

ENGINE_NODISCARD EngineResult fps_interaction_focus_revalidate(
    const FpsInteractionFocusConfig *config,
    const FpsPlayer *player,
    const FpsHospital *hospital,
    const FpsMonster *monsters,
    uint32_t monster_count,
    bool is_lying_on_gurney,
    uint32_t occupied_gurney_index,
    const FpsInteractionFocus *focus,
    bool *out_valid);

ENGINE_NODISCARD EngineResult fps_interaction_tooltip_format(
    const FpsInteractionFocus *focus,
    const InputActionMap *optional_map,
    I18nContext *optional_i18n,
    FpsInteractionTooltip *out_tooltip);

#endif
