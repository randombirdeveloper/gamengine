#ifndef GAME_FPS_UI_FEEDBACK_H
#define GAME_FPS_UI_FEEDBACK_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_ui_feedback_defs.h"
#include "math/vec4.h"

typedef struct FpsUiFeedbackState {
    float tooltip_alpha;
    float hit_marker_timer;
    float kill_marker_timer;
    float damage_flash_timer;
    float slot_switch_timer;
    uint32_t last_active_slot;
    uint32_t last_player_health;
    uint32_t last_kill_count;
    bool is_hit_active;
    bool is_kill_active;
    bool reduced_motion;
    bool is_initialized;
} FpsUiFeedbackState;

ENGINE_NODISCARD EngineResult fps_ui_feedback_init(
    FpsUiFeedbackState *state);

ENGINE_NODISCARD EngineResult fps_ui_feedback_set_reduced_motion(
    FpsUiFeedbackState *state,
    bool reduced);

ENGINE_NODISCARD EngineResult fps_ui_feedback_on_damage(
    FpsUiFeedbackState *state,
    uint32_t damage);

ENGINE_NODISCARD EngineResult fps_ui_feedback_update(
    FpsUiFeedbackState *state,
    const FpsRenderSnapshot *snapshot,
    float ui_delta_time,
    bool is_paused);

ENGINE_NODISCARD EngineResult fps_ui_feedback_get_tooltip_alpha(
    const FpsUiFeedbackState *state,
    float *out_alpha);

ENGINE_NODISCARD EngineResult fps_ui_feedback_get_hit_marker(
    const FpsUiFeedbackState *state,
    bool *out_active,
    Vec4 *out_color);

ENGINE_NODISCARD EngineResult fps_ui_feedback_get_damage_flash_alpha(
    const FpsUiFeedbackState *state,
    float *out_alpha);

ENGINE_NODISCARD EngineResult fps_ui_feedback_get_slot_switch_alpha(
    const FpsUiFeedbackState *state,
    float *out_alpha);

bool fps_ui_feedback_is_low_ammo(
    const FpsWeaponSlot *slot,
    const FpsWeaponSettings *settings,
    uint32_t slot_idx);

#endif