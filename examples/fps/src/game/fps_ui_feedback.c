#include "game/fps_ui_feedback.h"
#include <string.h>
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_ui_feedback_init(FpsUiFeedbackState *state)
{
    if (state == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(state, (int)FPS_UI_FEEDBACK_U32_ZERO, sizeof(*state));
    state->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_set_reduced_motion(FpsUiFeedbackState *state, bool reduced)
{
    if (state == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    state->reduced_motion = reduced;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_on_damage(FpsUiFeedbackState *state, uint32_t damage)
{
    if (state == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (damage > FPS_UI_FEEDBACK_U32_ZERO) {
        state->hit_marker_timer = FPS_UI_FEEDBACK_HIT_TIME;
        state->is_hit_active = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_update(
    FpsUiFeedbackState *state, const FpsRenderSnapshot *s, float dt, bool is_paused)
{
    if (state == NULL || s == NULL || dt < FPS_UI_FEEDBACK_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (state->reduced_motion) {
        state->tooltip_alpha = s->tooltip.is_visible ? FPS_UI_FEEDBACK_F32_ONE : FPS_UI_FEEDBACK_F32_ZERO;
    } else if (s->tooltip.is_visible) {
        float step = dt / FPS_UI_FEEDBACK_FADE_IN_TIME;
        state->tooltip_alpha = math_clamp_f32(state->tooltip_alpha + step, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_F32_ONE);
    } else {
        float step = dt / FPS_UI_FEEDBACK_FADE_OUT_TIME;
        state->tooltip_alpha = math_clamp_f32(state->tooltip_alpha - step, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_F32_ONE);
    }

    if (!is_paused) {
        if (state->last_player_health > FPS_UI_FEEDBACK_U32_ZERO && s->player.health < state->last_player_health) {
            state->damage_flash_timer = FPS_UI_FEEDBACK_DAMAGE_FLASH_TIME;
        }
        if (s->kill_count > state->last_kill_count) {
            state->kill_marker_timer = FPS_UI_FEEDBACK_KILL_TIME;
            state->is_kill_active = true;
        }
        if (s->weapons.active_slot != state->last_active_slot) {
            state->slot_switch_timer = FPS_UI_FEEDBACK_SLOT_SWITCH_TIME;
        }
        if (state->damage_flash_timer > FPS_UI_FEEDBACK_F32_ZERO) {
            state->damage_flash_timer = math_clamp_f32(state->damage_flash_timer - dt, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_DAMAGE_FLASH_TIME);
        }
        if (state->kill_marker_timer > FPS_UI_FEEDBACK_F32_ZERO) {
            state->kill_marker_timer = math_clamp_f32(state->kill_marker_timer - dt, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_KILL_TIME);
            if (state->kill_marker_timer <= FPS_UI_FEEDBACK_F32_ZERO) state->is_kill_active = false;
        }
        if (state->hit_marker_timer > FPS_UI_FEEDBACK_F32_ZERO) {
            state->hit_marker_timer = math_clamp_f32(state->hit_marker_timer - dt, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_HIT_TIME);
            if (state->hit_marker_timer <= FPS_UI_FEEDBACK_F32_ZERO) state->is_hit_active = false;
        }
        if (state->slot_switch_timer > FPS_UI_FEEDBACK_F32_ZERO) {
            state->slot_switch_timer = math_clamp_f32(state->slot_switch_timer - dt, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_SLOT_SWITCH_TIME);
        }
        state->last_player_health = s->player.health;
        state->last_kill_count = s->kill_count;
        state->last_active_slot = s->weapons.active_slot;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_get_tooltip_alpha(const FpsUiFeedbackState *state, float *out_alpha)
{
    if (state == NULL || out_alpha == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_alpha = state->tooltip_alpha;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_get_hit_marker(
    const FpsUiFeedbackState *state, bool *out_active, Vec4 *out_color)
{
    if (state == NULL || out_active == NULL || out_color == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (state->is_kill_active && state->kill_marker_timer > FPS_UI_FEEDBACK_F32_ZERO) {
        *out_active = true;
        *out_color = FPS_UI_FEEDBACK_COLOR_KILL;
    } else if (state->is_hit_active && state->hit_marker_timer > FPS_UI_FEEDBACK_F32_ZERO) {
        *out_active = true;
        *out_color = FPS_UI_FEEDBACK_COLOR_HIT;
    } else {
        *out_active = false;
        *out_color = FPS_UI_FEEDBACK_COLOR_HIT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_get_damage_flash_alpha(const FpsUiFeedbackState *state, float *out_alpha)
{
    if (state == NULL || out_alpha == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (state->reduced_motion) {
        *out_alpha = (state->damage_flash_timer > FPS_UI_FEEDBACK_F32_ZERO) ? FPS_UI_FEEDBACK_F32_HALF : FPS_UI_FEEDBACK_F32_ZERO;
    } else {
        *out_alpha = math_clamp_f32(state->damage_flash_timer / FPS_UI_FEEDBACK_DAMAGE_FLASH_TIME, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_F32_ONE);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_feedback_get_slot_switch_alpha(const FpsUiFeedbackState *state, float *out_alpha)
{
    if (state == NULL || out_alpha == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (state->reduced_motion) {
        *out_alpha = FPS_UI_FEEDBACK_F32_ZERO;
    } else {
        *out_alpha = math_clamp_f32(state->slot_switch_timer / FPS_UI_FEEDBACK_SLOT_SWITCH_TIME, FPS_UI_FEEDBACK_F32_ZERO, FPS_UI_FEEDBACK_F32_ONE);
    }
    return ENGINE_RESULT_OK;
}

bool fps_ui_feedback_is_low_ammo(
    const FpsWeaponSlot *slot, const FpsWeaponSettings *settings, uint32_t slot_idx)
{
    if (slot == NULL || settings == NULL || slot_idx >= FPS_WEAPON_COUNT || slot_idx == FPS_WEAPON_KNIFE) {
        return false;
    }
    uint32_t cap = settings->weapons[slot_idx].magazine_capacity;
    if (cap == FPS_UI_FEEDBACK_U32_ZERO) return false;
    float threshold = (float)cap * FPS_UI_FEEDBACK_LOW_AMMO_RATIO;
    return (float)slot->current_mag <= threshold;
}