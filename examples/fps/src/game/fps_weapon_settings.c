#include "game/fps_weapon_settings.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_weapon_settings_defs.h"

static EngineResult read_tuple(ConfigStore *store, const char *key, uint32_t count, double *values)
{
    ConfigFieldSchema schema = {key, count == FPS_U32_THREE ? CONFIG_VALUE_TYPE_VEC3 : CONFIG_VALUE_TYPE_VEC4,
        true, -FPS_WEAPON_PROFILE_VALUE_LIMIT, FPS_WEAPON_PROFILE_VALUE_LIMIT};
    EngineResult status = config_schema_validate_section(store, &schema, SIZE_ONE);
    if (status == ENGINE_RESULT_OK) {
        status = config_store_get_tuple(store, string_view_from_cstr(key), count, values);
    }
    return status;
}

static EngineResult read_profile(ConfigStore *store, const char *const *keys, FpsWeaponProfile *profile)
{
    double values[FPS_WEAPON_SETTING_FIELD_COUNT][FPS_U32_FOUR] = {0};
    for (uint32_t field = U32_ZERO; field < FPS_WEAPON_SETTING_FIELD_COUNT; field += U32_ONE) {
        uint32_t count = field >= FPS_U32_FOUR ? FPS_U32_THREE : FPS_U32_FOUR;
        EngineResult status = read_tuple(store, keys[field], count, values[field]);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t field = U32_ZERO; field < FPS_U32_FOUR; field += U32_ONE) {
        double value = values[U32_ZERO][field];
        if (value < DOUBLE_ZERO || floor(value) != value) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    }
    double pellets = values[U32_ONE][U32_TWO];
    if (pellets < (double)FPS_F32_ONE || pellets > (double)FPS_WEAPON_MAX_PELLETS || floor(pellets) != pellets) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    profile->damage = (uint32_t)values[U32_ZERO][U32_ZERO];
    profile->backstab_damage = (uint32_t)values[U32_ZERO][U32_ONE];
    profile->magazine_capacity = (uint32_t)values[U32_ZERO][U32_TWO];
    profile->reserve_ammo = (uint32_t)values[U32_ZERO][FPS_U32_THREE];
    profile->fire_interval_seconds = (float)values[U32_ONE][U32_ZERO];
    profile->reload_seconds = (float)values[U32_ONE][U32_ONE];
    profile->pellet_count = (uint32_t)pellets;
    profile->range = (float)values[U32_ONE][FPS_U32_THREE];
    profile->recoil_pitch_degrees = (float)values[U32_TWO][U32_ZERO];
    profile->recoil_yaw_degrees = (float)values[U32_TWO][U32_ONE];
    profile->recoil_recovery = (float)values[U32_TWO][U32_TWO];
    profile->recoil_limit_degrees = (float)values[U32_TWO][FPS_U32_THREE];
    profile->spread_base_degrees = (float)values[FPS_U32_THREE][U32_ZERO];
    profile->spread_step_degrees = (float)values[FPS_U32_THREE][U32_ONE];
    profile->spread_limit_degrees = (float)values[FPS_U32_THREE][U32_TWO];
    profile->spread_recovery = (float)values[FPS_U32_THREE][FPS_U32_THREE];
    profile->muzzle_offset = vec3_create((float)values[FPS_U32_FOUR][U32_ZERO],
        (float)values[FPS_U32_FOUR][U32_ONE], (float)values[FPS_U32_FOUR][U32_TWO]);
    profile->grip_socket = vec3_create((float)values[FPS_WEAPON_SOCKET_GRIP_FIELD][U32_ZERO],
        (float)values[FPS_WEAPON_SOCKET_GRIP_FIELD][U32_ONE], (float)values[FPS_WEAPON_SOCKET_GRIP_FIELD][U32_TWO]);
    profile->magwell_socket = vec3_create((float)values[FPS_WEAPON_SOCKET_MAGWELL_FIELD][U32_ZERO],
        (float)values[FPS_WEAPON_SOCKET_MAGWELL_FIELD][U32_ONE], (float)values[FPS_WEAPON_SOCKET_MAGWELL_FIELD][U32_TWO]);
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_settings_validate(const FpsWeaponSettings *settings)
{
    if (settings == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t index = U32_ZERO; index < FPS_WEAPON_COUNT; index += U32_ONE) {
        const FpsWeaponProfile *profile = &settings->weapons[index];
        const float values[] = {profile->fire_interval_seconds, profile->reload_seconds, profile->range,
            profile->recoil_pitch_degrees, profile->recoil_yaw_degrees, profile->recoil_recovery,
            profile->recoil_limit_degrees, profile->spread_base_degrees, profile->spread_step_degrees,
            profile->spread_limit_degrees, profile->spread_recovery};
        for (size_t field = INDEX_FIRST; field < sizeof(values) / sizeof(values[INDEX_FIRST]); field += INDEX_STEP) {
            if (!isfinite(values[field]) || values[field] < FLOAT_ZERO || values[field] > (float)FPS_WEAPON_PROFILE_VALUE_LIMIT) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
        if (profile->damage == U32_ZERO || profile->magazine_capacity == U32_ZERO ||
            profile->damage > FPS_WEAPON_PROFILE_VALUE_LIMIT || profile->backstab_damage > FPS_WEAPON_PROFILE_VALUE_LIMIT ||
            profile->magazine_capacity > FPS_WEAPON_PROFILE_VALUE_LIMIT || profile->reserve_ammo > FPS_WEAPON_PROFILE_VALUE_LIMIT ||
            profile->pellet_count == U32_ZERO || profile->pellet_count > FPS_WEAPON_MAX_PELLETS ||
            profile->fire_interval_seconds <= FLOAT_ZERO || profile->range <= FLOAT_ZERO ||
            (index != FPS_WEAPON_KNIFE && profile->reload_seconds <= FLOAT_ZERO) ||
            profile->spread_base_degrees > profile->spread_limit_degrees ||
            !isfinite(profile->muzzle_offset.x) || !isfinite(profile->muzzle_offset.y) || !isfinite(profile->muzzle_offset.z)) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    EngineResult status = fps_reload_timeline_validate(&settings->magazine_reload, false);
    if (status == ENGINE_RESULT_OK) { status = fps_reload_timeline_validate(&settings->tube_reload, true); }
    return status;
}

EngineResult fps_weapon_settings_load(Allocator *allocator, VfsContext *vfs, FpsWeaponSettings *out_settings)
{
    if (allocator == NULL || vfs == NULL || out_settings == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_WEAPON_SETTINGS_URI), allocator);
    static const char *const keys[FPS_WEAPON_COUNT][FPS_WEAPON_SETTING_FIELD_COUNT] = FPS_WEAPON_SETTING_KEYS;
    FpsWeaponSettings settings = {0};
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_WEAPON_COUNT; index += U32_ONE) {
        status = read_profile(store, keys[index], &settings.weapons[index]);
    }
    if (status == ENGINE_RESULT_OK) { status = fps_reload_timeline_load(allocator, vfs, &settings.magazine_reload, &settings.tube_reload); }
    if (status == ENGINE_RESULT_OK) { status = fps_weapon_settings_validate(&settings); }
    if (status == ENGINE_RESULT_OK) { status = fps_render_settings_load(allocator, vfs, &settings.presentation); }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_settings = settings; }
    return status;
}
