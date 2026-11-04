#include "game/fps_interaction_tuning.h"
#include <math.h>
#include <stddef.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "game/fps_interaction_tuning_defs.h"

typedef struct FpsTuningField {
    const char *key;
    double minimum;
    double maximum;
    size_t offset;
} FpsTuningField;

static const FpsTuningField FIELDS[FPS_TUNING_FIELD_COUNT] = {
    {FPS_TUNING_KEY_MAG_LIFETIME, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, magazine.lifetime_seconds)},
    {FPS_TUNING_KEY_MAG_GRAVITY, FPS_TUNING_MIN_GRAVITY, FPS_TUNING_MAX_GRAVITY, offsetof(FpsInteractionTuning, magazine.gravity)},
    {FPS_TUNING_KEY_MAG_DRAG, FPS_TUNING_MIN_DRAG, FPS_TUNING_MAX_DRAG, offsetof(FpsInteractionTuning, magazine.drag)},
    {FPS_TUNING_KEY_MAG_BOUNCE, FPS_TUNING_MIN_BOUNCE, FPS_TUNING_MAX_BOUNCE, offsetof(FpsInteractionTuning, magazine.bounce)},
    {FPS_TUNING_KEY_MAG_FLOOR, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, magazine.floor_y)},
    {FPS_TUNING_KEY_MAG_RAY_OFFSET, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, magazine.ray_origin_offset_y)},
    {FPS_TUNING_KEY_MAG_RAY_DISTANCE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, magazine.ray_max_distance)},
    {FPS_TUNING_KEY_HAND_REACH, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, hand.reach_seconds)},
    {FPS_TUNING_KEY_HAND_GRASP, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, hand.grasp_seconds)},
    {FPS_TUNING_KEY_HAND_MOVE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, hand.move_leaf_seconds)},
    {FPS_TUNING_KEY_HAND_LOCKED, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, hand.locked_jiggle_seconds)},
    {FPS_TUNING_KEY_HAND_RELEASE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, hand.release_seconds)},
    {FPS_TUNING_KEY_GURNEY_APPROACH, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney.approach_seconds)},
    {FPS_TUNING_KEY_GURNEY_LOWER, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney.lowering_seconds)},
    {FPS_TUNING_KEY_GURNEY_RISE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney.rising_seconds)}
};

EngineResult fps_interaction_tuning_validate(const FpsInteractionTuning *tuning)
{
    if (tuning == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    const uint8_t *bytes = (const uint8_t *)tuning;
    for (uint32_t index = U32_ZERO; index < FPS_TUNING_FIELD_COUNT; index += U32_ONE) {
        float value = *(const float *)(const void *)(bytes + FIELDS[index].offset);
        double comparable = (double)value;
        if (!isfinite(value) || comparable < FIELDS[index].minimum || comparable > FIELDS[index].maximum) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_interaction_tuning_load(
    Allocator *allocator, VfsContext *vfs, FpsInteractionTuning *out_tuning)
{
    if (allocator == NULL || vfs == NULL || out_tuning == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    ConfigStore *store = NULL;
    FpsInteractionTuning tuning = {0};
    EngineResult status = config_store_create(allocator, &store);
    if (engine_result_is_ok(status)) {
        status = config_parser_load_vfs(
            store, vfs, string_view_from_cstr(FPS_INTERACTION_TUNING_URI), allocator);
    }
    uint8_t *bytes = (uint8_t *)&tuning;
    for (uint32_t index = U32_ZERO; engine_result_is_ok(status) && index < FPS_TUNING_FIELD_COUNT; index += U32_ONE) {
        double value = DOUBLE_ZERO;
        status = config_store_get_float64(store, string_view_from_cstr(FIELDS[index].key), &value);
        if (engine_result_is_ok(status)) {
            *(float *)(void *)(bytes + FIELDS[index].offset) = (float)value;
        }
    }
    if (engine_result_is_ok(status)) status = fps_interaction_tuning_validate(&tuning);
    if (store != NULL) engine_result_ignore(config_store_destroy(store));
    if (engine_result_is_error(status)) {
        if (status == ENGINE_RESULT_ERR_NOT_FOUND) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        return status;
    }
    *out_tuning = tuning;
    return ENGINE_RESULT_OK;
}
