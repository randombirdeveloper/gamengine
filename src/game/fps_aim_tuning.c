#include "game/fps_aim_tuning.h"
#include <math.h>
#include <string.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"

EngineResult fps_aim_tuning_validate(const FpsAimSettings *settings)
{
    if (settings == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (settings->mode != FPS_AIM_MODE_HOLD && settings->mode != FPS_AIM_MODE_TOGGLE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(settings->wheel_deadzone) || settings->wheel_deadzone < FPS_AIM_MIN_WHEEL_DEADZONE ||
        settings->wheel_deadzone > FPS_AIM_MAX_WHEEL_DEADZONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(settings->stage_blend_seconds) || settings->stage_blend_seconds < FPS_AIM_MIN_STAGE_BLEND ||
        settings->stage_blend_seconds > FPS_AIM_MAX_STAGE_BLEND) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(settings->look_sensitivity_scale) || settings->look_sensitivity_scale < FPS_AIM_MIN_SENSITIVITY_SCALE ||
        settings->look_sensitivity_scale > FPS_AIM_MAX_SENSITIVITY_SCALE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_aim_scope_validate(const FpsAimWeaponScope *scope)
{
    if (scope == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!scope->enabled) {
        return ENGINE_RESULT_OK;
    }
    if (scope->stage_count < FPS_AIM_STAGE_MIN_COUNT || scope->stage_count > FPS_AIM_STAGE_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = FPS_AIM_U32_ZERO; i < scope->stage_count; ++i) {
        if (!isfinite(scope->stages[i]) || scope->stages[i] < FPS_AIM_MIN_STAGE_MAG ||
            scope->stages[i] > FPS_AIM_MAX_STAGE_MAG) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    if (!isfinite(scope->blend_seconds) || scope->blend_seconds < FPS_AIM_MIN_BLEND_SECONDS ||
        scope->blend_seconds > FPS_AIM_MAX_BLEND_SECONDS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(scope->scope_sensitivity) || scope->scope_sensitivity < FPS_AIM_MIN_SCOPE_SENS ||
        scope->scope_sensitivity > FPS_AIM_MAX_SCOPE_SENS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(scope->kick_scale) || scope->kick_scale < FPS_AIM_MIN_KICK_SCALE ||
        scope->kick_scale > FPS_AIM_MAX_KICK_SCALE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(scope->move_scale) || scope->move_scale < FPS_AIM_MIN_MOVE_SCALE ||
        scope->move_scale > FPS_AIM_MAX_MOVE_SCALE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(scope->spread_scale) || scope->spread_scale < FPS_AIM_MIN_SPREAD_SCALE ||
        scope->spread_scale > FPS_AIM_MAX_SPREAD_SCALE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!isfinite(scope->move_spread_degrees) || scope->move_spread_degrees < FPS_AIM_MIN_MOVE_SPREAD_DEG ||
        scope->move_spread_degrees > FPS_AIM_MAX_MOVE_SPREAD_DEG) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_aim_tuning_load(
    Allocator *allocator,
    VfsContext *vfs,
    FpsAimSettings *out_settings)
{
    if (allocator == NULL || vfs == NULL || out_settings == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_settings->mode = FPS_AIM_MODE_HOLD;
    out_settings->wheel_deadzone = FPS_AIM_DEFAULT_WHEEL_DEADZONE;
    out_settings->stage_blend_seconds = FPS_AIM_DEFAULT_STAGE_BLEND_SECONDS;
    out_settings->look_sensitivity_scale = FPS_AIM_DEFAULT_SENSITIVITY_SCALE;

    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_AIM_SETTINGS_URI), allocator);
    if (status == ENGINE_RESULT_ERR_NOT_FOUND) {
        engine_result_ignore(config_store_destroy(store));
        return ENGINE_RESULT_OK;
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(store));
        return status;
    }

    StringView mode_str = {0};
    if (config_store_get_string(store, string_view_from_cstr(FPS_AIM_KEY_MODE), &mode_str) == ENGINE_RESULT_OK) {
        if (string_view_equals(mode_str, string_view_from_cstr(FPS_AIM_MODE_STR_TOGGLE))) {
            out_settings->mode = FPS_AIM_MODE_TOGGLE;
        } else {
            out_settings->mode = FPS_AIM_MODE_HOLD;
        }
    }
    double deadzone = DOUBLE_ZERO;
    if (config_store_get_float64(store, string_view_from_cstr(FPS_AIM_KEY_WHEEL_DEADZONE), &deadzone) == ENGINE_RESULT_OK) {
        out_settings->wheel_deadzone = (float)deadzone;
    }
    double stage_blend = DOUBLE_ZERO;
    if (config_store_get_float64(store, string_view_from_cstr(FPS_AIM_KEY_STAGE_BLEND), &stage_blend) == ENGINE_RESULT_OK) {
        out_settings->stage_blend_seconds = (float)stage_blend;
    }
    double sens_scale = DOUBLE_ZERO;
    if (config_store_get_float64(store, string_view_from_cstr(FPS_AIM_KEY_SENS_SCALE), &sens_scale) == ENGINE_RESULT_OK) {
        out_settings->look_sensitivity_scale = (float)sens_scale;
    }

    engine_result_ignore(config_store_destroy(store));
    return fps_aim_tuning_validate(out_settings);
}
