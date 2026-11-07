#include "game/fps_render_settings.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_render_settings_defs.h"

static EngineResult read_vector(ConfigStore *store, const char *key, double limit, Vec3 *out_vector)
{
    double values[FPS_U32_THREE] = {0};
    EngineResult status = config_store_get_tuple(store, string_view_from_cstr(key), FPS_U32_THREE, values);
    if (status != ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    for (size_t index = INDEX_FIRST; index < FPS_U32_THREE; index += INDEX_STEP) {
        if (!isfinite(values[index]) || fabs(values[index]) > limit) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    }
    *out_vector = vec3_create((float)values[FPS_U32_ZERO], (float)values[FPS_U32_ONE], (float)values[FPS_U32_TWO]);
    return ENGINE_RESULT_OK;
}

static EngineResult read_settings(ConfigStore *store, FpsRenderSettings *settings)
{
    static const ConfigFieldSchema schema[] = {
        {FPS_RENDER_KEY_FOV, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_RENDER_MIN_FOV, FPS_RENDER_MAX_FOV},
        {FPS_RENDER_KEY_NEAR, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_RENDER_MIN_NEAR, FPS_RENDER_MAX_NEAR},
        {FPS_RENDER_KEY_FAR, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_RENDER_MIN_FAR, FPS_RENDER_MAX_FAR},
        {FPS_RENDER_KEY_HUD_HEIGHT, CONFIG_VALUE_TYPE_INT64, true, FPS_RENDER_MIN_HUD_HEIGHT, FPS_RENDER_MAX_HUD_HEIGHT}
    };
    EngineResult status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST]));
    if (status != ENGINE_RESULT_OK) { return status; }
    double value = DOUBLE_ZERO;
    engine_result_ignore(config_store_get_float64(store, string_view_from_cstr(FPS_RENDER_KEY_FOV), &value));
    settings->fov_degrees = (float)value;
    engine_result_ignore(config_store_get_float64(store, string_view_from_cstr(FPS_RENDER_KEY_NEAR), &value));
    settings->near_plane = (float)value;
    engine_result_ignore(config_store_get_float64(store, string_view_from_cstr(FPS_RENDER_KEY_FAR), &value));
    settings->far_plane = (float)value;
    int64_t hud_height = I32_ZERO;
    status = config_store_get_int64(store, string_view_from_cstr(FPS_RENDER_KEY_HUD_HEIGHT), &hud_height);
    if (status != ENGINE_RESULT_OK) { return status; }
    settings->hud_reference_height = (uint32_t)hud_height;
    status = read_vector(store, FPS_RENDER_KEY_THERMAL_HEAT, FPS_RENDER_MAX_HEAT, &settings->thermal_heat);
    if (status != ENGINE_RESULT_OK || settings->thermal_heat.x < FPS_F32_ZERO ||
        settings->thermal_heat.z <= settings->thermal_heat.x || settings->thermal_heat.y <= settings->thermal_heat.z) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    double motion[FPS_U32_FOUR] = {0};
    status = read_vector(store, FPS_RENDER_KEY_LAMP_DIMENSIONS, FPS_RENDER_MAX_MODEL_SCALE, &settings->ceiling_lamp_dimensions);
    if (status == ENGINE_RESULT_OK) { status = read_vector(store, FPS_RENDER_KEY_LIGHT_RESPONSE, FPS_RENDER_MAX_MODEL_SCALE, &settings->light_response); }
    if (status != ENGINE_RESULT_OK || settings->ceiling_lamp_dimensions.x <= FPS_F32_ZERO ||
        settings->ceiling_lamp_dimensions.y <= FPS_F32_ZERO || settings->ceiling_lamp_dimensions.z <= FPS_F32_ZERO ||
        settings->light_response.x <= FPS_F32_ZERO || settings->light_response.y <= FPS_F32_ZERO ||
        settings->light_response.z < FPS_F32_ZERO || settings->light_response.z > FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (config_store_get_tuple(store, string_view_from_cstr(FPS_RENDER_KEY_MOTION), FPS_U32_FOUR, motion) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_U32_FOUR; index += FPS_U32_ONE) {
        if (!isfinite(motion[index]) || motion[index] < DOUBLE_ZERO || motion[index] > FPS_RENDER_MAX_ROTATION) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    if (motion[FPS_U32_ONE] > FPS_RENDER_MAX_BOB || motion[FPS_U32_TWO] > FPS_RENDER_MAX_RECOIL_SCALE) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    settings->viewmodel_motion = vec4_create((float)motion[FPS_U32_ZERO], (float)motion[FPS_U32_ONE],
        (float)motion[FPS_U32_TWO], (float)motion[FPS_U32_THREE]);
    static const char *const offsets[] = FPS_RENDER_KEY_OFFSETS;
    static const char *const rotations[] = FPS_RENDER_KEY_ROTATIONS;
    static const char *const scales[] = FPS_RENDER_KEY_SCALES;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_COUNT; index += FPS_U32_ONE) {
        FpsViewmodelProfile *profile = &settings->weapons[index];
        status = read_vector(store, offsets[index], FPS_RENDER_MAX_OFFSET, &profile->offset);
        if (status == ENGINE_RESULT_OK) { status = read_vector(store, rotations[index], FPS_RENDER_MAX_ROTATION, &profile->rotation_degrees); }
        if (status != ENGINE_RESULT_OK ||
            config_store_get_float64(store, string_view_from_cstr(scales[index]), &value) != ENGINE_RESULT_OK ||
            !isfinite(value) || value <= DOUBLE_ZERO || value > FPS_RENDER_MAX_MODEL_SCALE) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        profile->scale = (float)value;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_render_settings_load(Allocator *allocator, VfsContext *vfs, FpsRenderSettings *out_settings)
{
    if (allocator == NULL || vfs == NULL || out_settings == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_RENDER_SETTINGS_URI), allocator);
    FpsRenderSettings settings = {0};
    if (status == ENGINE_RESULT_OK) { status = read_settings(store, &settings); }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_settings = settings; }
    return status;
}
