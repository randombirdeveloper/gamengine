#include "game/fps_level_settings.h"
#include <math.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_hospital_defs.h"
#include "game/fps_level_settings_defs.h"
#include "game/fps_hospital_props.h"
#include "game/fps_monster_navigation_defs.h"
#include "math/scalar_ops.h"

static bool door_on_room(const FpsHospitalDoor *door, const FpsHospitalRoom *room)
{
    float dx = fabsf(door->position.x - room->center.x);
    float dz = fabsf(door->position.z - room->center.z);
    return (fabsf(dx - room->extents.x) <= MATH_EPSILON_F32 && dz + FPS_DOORWAY_HALF_WIDTH < room->extents.z) ||
        (fabsf(dz - room->extents.z) <= MATH_EPSILON_F32 && dx + FPS_DOORWAY_HALF_WIDTH < room->extents.x);
}

static EngineResult validate_layout(const FpsHospital *hospital)
{
    bool reachable[FPS_HOSPITAL_ROOM_COUNT] = {0};
    reachable[FPS_U32_ZERO] = true;
    uint32_t endpoints[FPS_HOSPITAL_DOOR_COUNT][FPS_U32_TWO] = {0};
    for (uint32_t door = FPS_U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += FPS_U32_ONE) {
        uint32_t count = FPS_U32_ZERO;
        for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
            if (!door_on_room(&hospital->doors[door], &hospital->rooms[room])) { continue; }
            if (count == FPS_U32_TWO) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
            endpoints[door][count++] = room;
        }
        if (count != FPS_U32_TWO) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    }
    for (uint32_t a = FPS_U32_ZERO; a < FPS_HOSPITAL_ROOM_COUNT; a += FPS_U32_ONE) {
        const FpsHospitalRoom *room = &hospital->rooms[a];
        for (uint32_t b = a + FPS_U32_ONE; b < FPS_HOSPITAL_ROOM_COUNT; b += FPS_U32_ONE) {
            const FpsHospitalRoom *other = &hospital->rooms[b];
            if (fabsf(room->center.x - other->center.x) < room->extents.x + other->extents.x - MATH_EPSILON_F32 &&
                fabsf(room->center.z - other->center.z) < room->extents.z + other->extents.z - MATH_EPSILON_F32) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
    }
    for (uint32_t step = FPS_U32_ZERO; step < FPS_HOSPITAL_ROOM_COUNT; step += FPS_U32_ONE) {
        for (uint32_t door = FPS_U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += FPS_U32_ONE) {
            uint32_t a = endpoints[door][FPS_U32_ZERO];
            uint32_t b = endpoints[door][FPS_U32_ONE];
            if (reachable[a] || reachable[b]) { reachable[a] = true; reachable[b] = true; }
        }
    }
    for (uint32_t room = FPS_U32_ZERO; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        if (!reachable[room]) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult read_layout(ConfigStore *store, FpsHospital *hospital)
{
    static const char *const rooms[] = FPS_LEVEL_ROOM_KEYS;
    static const char *const doors[] = FPS_LEVEL_DOOR_KEYS;
    double custom_extents[FPS_U32_THREE] = {0};
    if (config_store_get_tuple(store, string_view_from_cstr(FPS_LEVEL_ROOM_EXTENTS_KEY), FPS_U32_THREE, custom_extents) == ENGINE_RESULT_OK) {
        for (uint32_t axis = FPS_U32_ZERO; axis < FPS_U32_THREE; axis += FPS_U32_ONE) {
            if (!isfinite(custom_extents[axis]) || custom_extents[axis] < FPS_LEVEL_MIN_EXTENT ||
                custom_extents[axis] > FPS_LEVEL_MAX_EXTENT) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
        Vec3 ext = vec3_create((float)custom_extents[FPS_U32_ZERO], (float)custom_extents[FPS_U32_ONE], (float)custom_extents[FPS_U32_TWO]);
        for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_ROOM_COUNT; index += FPS_U32_ONE) {
            hospital->rooms[index].extents = ext;
        }
    }
    uint32_t monster_count = FPS_U32_ZERO;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_ROOM_COUNT; index += FPS_U32_ONE) {
        double values[FPS_U32_THREE] = {0};
        if (config_store_get_tuple(store, string_view_from_cstr(rooms[index]), FPS_U32_THREE, values) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        for (uint32_t axis = FPS_U32_ZERO; axis < FPS_U32_THREE; axis += FPS_U32_ONE) {
            if (!isfinite(values[axis])) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        }
        FpsHospitalRoom *room = &hospital->rooms[index];
        if (values[FPS_U32_ZERO] - (double)room->extents.x < (double)FPS_HOSPITAL_BOUND_MIN_X ||
            values[FPS_U32_ZERO] + (double)room->extents.x > (double)FPS_HOSPITAL_BOUND_MAX_X ||
            values[FPS_U32_ONE] - (double)room->extents.z < (double)FPS_HOSPITAL_BOUND_MIN_Z ||
            values[FPS_U32_ONE] + (double)room->extents.z > (double)FPS_HOSPITAL_BOUND_MAX_Z ||
            values[FPS_U32_TWO] < DOUBLE_ZERO || values[FPS_U32_TWO] > (double)FPS_MONSTER_MAX_COUNT ||
            floor(values[FPS_U32_TWO]) != values[FPS_U32_TWO]) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        room->center = vec3_create((float)values[FPS_U32_ZERO], FPS_F32_ZERO, (float)values[FPS_U32_ONE]);
        room->monster_spawn_count = (uint32_t)values[FPS_U32_TWO];
        monster_count += room->monster_spawn_count;
    }
    if (monster_count > FPS_MONSTER_MAX_COUNT || hospital->rooms[FPS_U32_ZERO].monster_spawn_count != FPS_U32_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    for (uint32_t index = FPS_U32_ZERO; index < FPS_HOSPITAL_DOOR_COUNT; index += FPS_U32_ONE) {
        double values[FPS_U32_TWO] = {0};
        if (config_store_get_tuple(store, string_view_from_cstr(doors[index]), FPS_U32_TWO, values) != ENGINE_RESULT_OK ||
            !isfinite(values[FPS_U32_ZERO]) || !isfinite(values[FPS_U32_ONE]) ||
            fabs(values[FPS_U32_ZERO]) > (double)FPS_HOSPITAL_BOUND_MAX_X ||
            fabs(values[FPS_U32_ONE]) > (double)FPS_HOSPITAL_BOUND_MAX_Z) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        hospital->doors[index].position = vec3_create((float)values[FPS_U32_ZERO], FPS_F32_ZERO, (float)values[FPS_U32_ONE]);
    }
    return validate_layout(hospital);
}

static EngineResult read_props(ConfigStore *store, FpsHospital *hospital)
{
    static const char *const placements[] = FPS_LEVEL_PROP_PLACEMENTS;
    static const char *const dimensions[] = FPS_LEVEL_PROP_DIMENSIONS;
    for (uint32_t kind = FPS_U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += FPS_U32_ONE) {
        double placement[FPS_U32_FOUR] = {0};
        double size[FPS_U32_THREE] = {0};
        if (config_store_get_tuple(store, string_view_from_cstr(placements[kind]), FPS_U32_FOUR, placement) != ENGINE_RESULT_OK ||
            config_store_get_tuple(store, string_view_from_cstr(dimensions[kind]), FPS_U32_THREE, size) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        for (uint32_t axis = FPS_U32_ZERO; axis < FPS_U32_FOUR; axis += FPS_U32_ONE) {
            if (!isfinite(placement[axis]) || fabs(placement[axis]) > FPS_LEVEL_MAX_PLACEMENT) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
        for (uint32_t axis = FPS_U32_ZERO; axis < FPS_U32_THREE; axis += FPS_U32_ONE) {
            if (!isfinite(size[axis]) || size[axis] <= DOUBLE_ZERO || size[axis] > FPS_LEVEL_MAX_PLACEMENT) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
        FpsHospitalPropProfile *prop = &hospital->props[kind];
        prop->placement = vec4_create((float)placement[FPS_U32_ZERO], (float)placement[FPS_U32_ONE],
            (float)placement[FPS_U32_TWO], (float)placement[FPS_U32_THREE]);
        prop->dimensions = vec3_create((float)size[FPS_U32_ZERO], (float)size[FPS_U32_ONE], (float)size[FPS_U32_TWO]);
    }
    hospital->has_props = true;
    for (uint32_t kind = FPS_U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += FPS_U32_ONE) {
        Mat4 model = {0};
        AABB3 bounds = {0};
        if (fps_hospital_prop_geometry(hospital, FPS_U32_ZERO, kind, &model, &bounds) != ENGINE_RESULT_OK) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        const FpsHospitalRoom *room = &hospital->rooms[FPS_U32_ZERO];
        if (bounds.min.x <= room->center.x - room->extents.x + FPS_HOSPITAL_WALL_THICK ||
            bounds.max.x >= room->center.x + room->extents.x - FPS_HOSPITAL_WALL_THICK ||
            bounds.min.z <= room->center.z - room->extents.z + FPS_HOSPITAL_WALL_THICK ||
            bounds.max.z >= room->center.z + room->extents.z - FPS_HOSPITAL_WALL_THICK || bounds.max.y >= room->extents.y) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    return ENGINE_RESULT_OK;
}

static EngineResult read_navigation(ConfigStore *store, FpsNavigationSettings *settings)
{
    static const ConfigFieldSchema schema[] = {
        {FPS_NAV_REACH_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_SETTING_MIN, FPS_NAV_CLEARANCE_MAX},
        {FPS_NAV_TARGET_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_SETTING_MIN, FPS_NAV_SETTING_MAX},
        {FPS_NAV_TIMEOUT_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_SETTING_MIN, FPS_NAV_SETTING_MAX},
        {FPS_NAV_SPEED_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_SETTING_MIN, FPS_NAV_SETTING_MAX},
        {FPS_NAV_AVOID_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_SETTING_MIN, FPS_NAV_SETTING_MAX},
        {FPS_NAV_CLEARANCE_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_NAV_CLEARANCE_MIN, FPS_NAV_CLEARANCE_MAX},
        {FPS_NAV_BUDGET_KEY, CONFIG_VALUE_TYPE_INT64, true, (double)U32_ONE, (double)FPS_MONSTER_MAX_COUNT}
    };
    float *fields[] = {&settings->waypoint_reach, &settings->target_displacement, &settings->stuck_timeout,
        &settings->stuck_speed, &settings->avoidance_force, &settings->clearance};
    size_t count = sizeof(schema) / sizeof(schema[INDEX_FIRST]);
    EngineResult status = config_schema_validate_section(store, schema, count);
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(fields) / sizeof(fields[INDEX_FIRST]); index += INDEX_STEP) {
        double value = DOUBLE_ZERO;
        status = config_store_get_float64(store, string_view_from_cstr(schema[index].key_path), &value);
        if (status == ENGINE_RESULT_OK) { *fields[index] = (float)value; }
    }
    int64_t budget = I64_ZERO;
    if (status == ENGINE_RESULT_OK) { status = config_store_get_int64(store, string_view_from_cstr(FPS_NAV_BUDGET_KEY), &budget); }
    if (status == ENGINE_RESULT_OK) { settings->path_queries_per_tick = (uint32_t)budget; }
    return status;
}

static EngineResult read_training_target(ConfigStore *store, FpsHospital *hospital)
{
    static const ConfigFieldSchema schema[] = {
        {FPS_TRAINING_HEALTH_KEY, CONFIG_VALUE_TYPE_INT64, true, FPS_TRAINING_HEALTH_MIN, FPS_TRAINING_HEALTH_MAX}
    };
    EngineResult status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST]));
    int64_t health = I64_ZERO;
    if (status == ENGINE_RESULT_OK) {
        status = config_store_get_int64(store, string_view_from_cstr(FPS_TRAINING_HEALTH_KEY), &health);
    }
    if (status == ENGINE_RESULT_OK) { hospital->training_target_health = (uint32_t)health; }
    return status;
}

EngineResult fps_level_settings_load(Allocator *allocator, VfsContext *vfs, FpsHospital *out_hospital)
{
    if (allocator == NULL || vfs == NULL || out_hospital == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_LEVEL_SETTINGS_URI), allocator);
    FpsHospital hospital = {0};
    if (status == ENGINE_RESULT_OK) { status = fps_hospital_init(&hospital); }
    if (status == ENGINE_RESULT_OK) { status = read_layout(store, &hospital); }
    if (status == ENGINE_RESULT_OK) { status = read_props(store, &hospital); }
    if (status == ENGINE_RESULT_OK) { status = read_navigation(store, &hospital.navigation); }
    if (status == ENGINE_RESULT_OK) { status = read_training_target(store, &hospital); }
    engine_result_ignore(config_store_destroy(store));
    if (status == ENGINE_RESULT_OK) { *out_hospital = hospital; }
    return status;
}
