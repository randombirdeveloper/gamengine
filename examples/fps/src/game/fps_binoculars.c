#include "game/fps_binoculars.h"
#include <string.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static const float k_zoom_levels[FPS_BINOCULARS_ZOOM_STEP_COUNT] = {
    FPS_BINOCULARS_ZOOM_1X,
    FPS_BINOCULARS_ZOOM_2X,
    FPS_BINOCULARS_ZOOM_4X,
    FPS_BINOCULARS_ZOOM_8X
};

EngineResult fps_binoculars_init(FpsBinoculars *b)
{
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(b, (int)INDEX_FIRST, sizeof(FpsBinoculars));
    b->state = FPS_BINOCULARS_STATE_STOWED;
    b->raise_blend = FPS_BINOCULARS_F32_ZERO;
    b->thermal_mode = FPS_BINOCULARS_MODE_WHITE_HOT;
    b->zoom_step = INDEX_FIRST;
    b->zoom_factor = FPS_BINOCULARS_ZOOM_1X;
    b->battery_level = FPS_BINOCULARS_DEFAULT_BATTERY;
    b->core_temp_c = FPS_BINOCULARS_DEFAULT_TEMP;
    b->nuc_timer = FPS_BINOCULARS_NUC_INTERVAL;
    return ENGINE_RESULT_OK;
}

EngineResult fps_binoculars_toggle(FpsBinoculars *b)
{
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (b->state == FPS_BINOCULARS_STATE_STOWED || b->state == FPS_BINOCULARS_STATE_STOWING) {
        b->state = FPS_BINOCULARS_STATE_EQUIPPING;
        b->transition_timer = FPS_BINOCULARS_EQUIP_DURATION * (FPS_BINOCULARS_F32_ONE - b->raise_blend);
    } else {
        b->state = FPS_BINOCULARS_STATE_STOWING;
        b->transition_timer = FPS_BINOCULARS_STOW_DURATION * b->raise_blend;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_binoculars_cycle_mode(FpsBinoculars *b)
{
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->thermal_mode = (b->thermal_mode + FPS_BINOCULARS_U32_ONE) % FPS_BINOCULARS_MODE_COUNT;
    return ENGINE_RESULT_OK;
}

EngineResult fps_binoculars_cycle_zoom(FpsBinoculars *b)
{
    if (b == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    b->zoom_step = (b->zoom_step + FPS_BINOCULARS_U32_ONE) % FPS_BINOCULARS_ZOOM_STEP_COUNT;
    b->zoom_factor = k_zoom_levels[b->zoom_step];
    return ENGINE_RESULT_OK;
}

EngineResult fps_binoculars_update(FpsBinoculars *b, float delta_time)
{
    if (b == NULL || delta_time < FPS_BINOCULARS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (b->state == FPS_BINOCULARS_STATE_EQUIPPING) {
        b->transition_timer -= delta_time;
        if (b->transition_timer <= FPS_BINOCULARS_F32_ZERO) {
            b->state = FPS_BINOCULARS_STATE_ACTIVE;
            b->raise_blend = FPS_BINOCULARS_F32_ONE;
            b->transition_timer = FPS_BINOCULARS_F32_ZERO;
        } else {
            b->raise_blend = FPS_BINOCULARS_F32_ONE - (b->transition_timer / FPS_BINOCULARS_EQUIP_DURATION);
        }
    } else if (b->state == FPS_BINOCULARS_STATE_STOWING) {
        b->transition_timer -= delta_time;
        if (b->transition_timer <= FPS_BINOCULARS_F32_ZERO) {
            b->state = FPS_BINOCULARS_STATE_STOWED;
            b->raise_blend = FPS_BINOCULARS_F32_ZERO;
            b->transition_timer = FPS_BINOCULARS_F32_ZERO;
        } else {
            b->raise_blend = b->transition_timer / FPS_BINOCULARS_STOW_DURATION;
        }
    }

    b->raise_blend = math_clamp_f32(b->raise_blend, FPS_BINOCULARS_F32_ZERO, FPS_BINOCULARS_F32_ONE);

    if (b->state == FPS_BINOCULARS_STATE_ACTIVE) {
        b->battery_level -= FPS_BINOCULARS_BATTERY_DRAIN_PER_SEC * delta_time;
        if (b->battery_level < FPS_BINOCULARS_F32_ZERO) {
            b->battery_level = FPS_BINOCULARS_F32_ZERO;
        }
        b->nuc_timer -= delta_time;
        if (b->nuc_timer <= FPS_BINOCULARS_F32_ZERO) {
            b->nuc_timer = FPS_BINOCULARS_NUC_INTERVAL;
        }
    }

    return ENGINE_RESULT_OK;
}

bool fps_binoculars_is_active(const FpsBinoculars *b)
{
    if (b == NULL) {
        return false;
    }
    return (b->state == FPS_BINOCULARS_STATE_ACTIVE || b->raise_blend > FPS_BINOCULARS_EPSILON);
}

float fps_binoculars_get_zoom(const FpsBinoculars *b)
{
    if (b == NULL) {
        return FPS_BINOCULARS_ZOOM_1X;
    }
    return b->zoom_factor;
}

uint32_t fps_binoculars_get_mode(const FpsBinoculars *b)
{
    if (b == NULL) {
        return FPS_BINOCULARS_MODE_WHITE_HOT;
    }
    return b->thermal_mode;
}
