#include "game/fps_interaction_tuning.h"
#include <math.h>
#include <stddef.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_interaction_tuning_defs.h"

typedef struct FpsTuningField {
    const char *key;
    double minimum;
    double maximum;
    size_t offset;
} FpsTuningField;

typedef struct FpsTuningU32Field {
    const char *key;
    int64_t minimum;
    int64_t maximum;
    size_t offset;
} FpsTuningU32Field;

static const FpsTuningField FIELDS[FPS_TUNING_FIELD_COUNT] = {
    {FPS_TUNING_KEY_SHOT_INTERVAL, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, tactical.shot_interval_seconds)},
    {FPS_TUNING_KEY_HEARING_RADIUS, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, tactical.hearing_radius)},
    {FPS_TUNING_KEY_CLEAR_SOUND, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, tactical.clear_sound_ratio)},
    {FPS_TUNING_KEY_UNCERTAINTY, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, tactical.uncertainty_radius)},
    {FPS_TUNING_KEY_SEARCH_SECONDS, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, tactical.search_seconds)},
    {FPS_TUNING_KEY_PLACEMENT_DISTANCE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, tactical.placement_distance)},
    {FPS_TUNING_KEY_FRAGMENT_SECONDS, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, tactical.fragment_seconds)},
    {FPS_TUNING_KEY_FRAGMENT_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, tactical.fragment_speed)},
    {FPS_TUNING_KEY_CRACK_GAP, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, tactical.crack_gap)},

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
    {FPS_TUNING_KEY_GURNEY_RISE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney.rising_seconds)},
    {FPS_TUNING_KEY_GURNEY_GRAB_HOLD, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney_mobility.grab_hold_seconds)},
    {FPS_TUNING_KEY_GURNEY_PUSH_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.push_speed)},
    {FPS_TUNING_KEY_GURNEY_PULL_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.pull_speed)},
    {FPS_TUNING_KEY_GURNEY_FAST_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.fast_push_speed)},
    {FPS_TUNING_KEY_GURNEY_TURN_SPEED, FPS_TUNING_MIN_ANGLE, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, gurney_mobility.turn_degrees_per_second)},
    {FPS_TUNING_KEY_GURNEY_SHOVE_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.shove_speed)},
    {FPS_TUNING_KEY_GURNEY_DECEL, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.rolling_deceleration)},
    {FPS_TUNING_KEY_GURNEY_WHEEL_SOUND, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.wheel_sound_radius)},
    {FPS_TUNING_KEY_GURNEY_IMPACT_SOUND, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.impact_sound_radius)},
    {FPS_TUNING_KEY_GURNEY_SOUND_SECONDS, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, gurney_mobility.sound_seconds)},
    {FPS_TUNING_KEY_GURNEY_HIDE_EYE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.hide_eye_height)},
    {FPS_TUNING_KEY_GURNEY_GRAB_DISTANCE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.grab_distance)},
    {FPS_TUNING_KEY_GURNEY_IMPACT_DISTANCE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, gurney_mobility.impact_distance)},
    {FPS_TUNING_KEY_GURNEY_BED_BOTTOM, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, gurney_mobility.geometry.bed_bottom_ratio)},
    {FPS_TUNING_KEY_GURNEY_BED_THICKNESS, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, gurney_mobility.geometry.bed_thickness_ratio)},
    {FPS_TUNING_KEY_GURNEY_CHASSIS_HEIGHT, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, gurney_mobility.geometry.chassis_height_ratio)},
    {FPS_TUNING_KEY_GURNEY_WHEEL_RADIUS, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, gurney_mobility.geometry.wheel_radius_ratio)},
    {FPS_TUNING_KEY_GURNEY_HIDE_CLEARANCE, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, gurney_mobility.geometry.hide_clearance)},
    {FPS_TUNING_KEY_ENERGY_MAX, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, energy.maximum)},
    {FPS_TUNING_KEY_ENERGY_SPRINT, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.sprint_drain_per_second)},
    {FPS_TUNING_KEY_ENERGY_JUMP, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.jump_cost)},
    {FPS_TUNING_KEY_ENERGY_PUSH, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.push_drain_per_second)},
    {FPS_TUNING_KEY_ENERGY_FAST_PUSH, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.fast_push_drain_per_second)},
    {FPS_TUNING_KEY_ENERGY_SHOVE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.shove_cost)},
    {FPS_TUNING_KEY_ENERGY_DELAY, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, energy.recovery_delay_seconds)},
    {FPS_TUNING_KEY_ENERGY_IDLE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.idle_recovery_per_second)},
    {FPS_TUNING_KEY_ENERGY_WALK, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.walk_recovery_per_second)},
    {FPS_TUNING_KEY_ENERGY_BED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.bed_recovery_per_second)},
    {FPS_TUNING_KEY_ENERGY_SETTLE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, energy.bed_settle_seconds)},
    {FPS_TUNING_KEY_ENERGY_LOW, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, energy.low_threshold)},
    {FPS_TUNING_KEY_ENERGY_ENTER, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, energy.exhausted_enter)},
    {FPS_TUNING_KEY_ENERGY_EXIT, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, energy.exhausted_exit)},
    {FPS_TUNING_KEY_ENERGY_MIN_WALK, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, energy.minimum_walk_multiplier)},
    {FPS_TUNING_KEY_ENERGY_MELEE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.melee_cost)},
    {FPS_TUNING_KEY_ENERGY_BREATH, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, energy.breath_drain_per_second)},
    {FPS_TUNING_KEY_THROW_GRAVITY, FPS_TUNING_MIN_GRAVITY, FPS_TUNING_MAX_GRAVITY, offsetof(FpsInteractionTuning, throwable.gravity)},
    {FPS_TUNING_KEY_THROW_DRAG, FPS_TUNING_MIN_DRAG, FPS_TUNING_MAX_DRAG, offsetof(FpsInteractionTuning, throwable.drag)},
    {FPS_TUNING_KEY_THROW_BOUNCE, FPS_TUNING_MIN_BOUNCE, FPS_TUNING_MAX_BOUNCE, offsetof(FpsInteractionTuning, throwable.bounce)},
    {FPS_TUNING_KEY_THROW_FLOOR, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, throwable.floor_y)},
    {FPS_TUNING_KEY_GRENADE_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_GRENADE].throw_speed)},
    {FPS_TUNING_KEY_GRENADE_UP, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_GRENADE].upward_speed)},
    {FPS_TUNING_KEY_GRENADE_FUSE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_GRENADE].fuse_seconds)},
    {FPS_TUNING_KEY_FLASH_SPEED, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_FLASH].throw_speed)},
    {FPS_TUNING_KEY_FLASH_UP, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_FLASH].upward_speed)},
    {FPS_TUNING_KEY_FLASH_FUSE, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.kinds[FPS_THROWABLE_KIND_FLASH].fuse_seconds)},
    {FPS_TUNING_KEY_GRENADE_RADIUS, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.grenade_radius)},
    {FPS_TUNING_KEY_FLASH_RADIUS, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.flash_radius)},
    {FPS_TUNING_KEY_FLASH_SECONDS, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.flash_seconds)},
    {FPS_TUNING_KEY_THROW_SCALE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.model_scale)},
    {FPS_TUNING_KEY_FLASH_OCCLUDED, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, throwable.flash.occluded_factor)},
    {FPS_TUNING_KEY_FLASH_FACING, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, throwable.flash.facing_weight)},
    {FPS_TUNING_KEY_MONSTER_BLIND_SEC, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.flash.monster_blind_seconds)},
    {FPS_TUNING_KEY_MONSTER_BLIND_SPD, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, throwable.flash.monster_blind_speed_factor)},
    {FPS_TUNING_KEY_MONSTER_BLIND_MIN, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, throwable.flash.monster_blind_min_falloff)},
    {FPS_TUNING_KEY_GRENADE_LIGHT_RAD, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.feedback.grenade_light_radius)},
    {FPS_TUNING_KEY_GRENADE_LIGHT_SEC, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.feedback.grenade_light_seconds)},
    {FPS_TUNING_KEY_GRENADE_SHAKE_AMP, FPS_TUNING_MIN_ANGLE, FPS_TUNING_MAX_ANGLE, offsetof(FpsInteractionTuning, throwable.feedback.grenade_shake_amplitude_degrees)},
    {FPS_TUNING_KEY_GRENADE_SHAKE_SEC, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.feedback.grenade_shake_seconds)},
    {FPS_TUNING_KEY_GRENADE_SHAKE_RAD, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.feedback.grenade_shake_radius)},
    {FPS_TUNING_KEY_FLASH_LIGHT_RAD, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.feedback.flash_light_radius)},
    {FPS_TUNING_KEY_FLASH_SPHERE_SEC, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, throwable.feedback.flash_sphere_seconds)},
    {FPS_TUNING_KEY_AUDIBLE_RAD, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, throwable.feedback.audible_radius)},
    {FPS_TUNING_KEY_PICKUP_REACH, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, pickup.reach_distance)},
    {FPS_TUNING_KEY_PICKUP_CONE, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, pickup.cone_half_angle_degrees)},
    {FPS_TUNING_KEY_PICKUP_FORWARD, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, pickup.forward_offset)},
    {FPS_TUNING_KEY_PICKUP_SPACING, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, pickup.lateral_spacing)},
    {FPS_TUNING_KEY_PICKUP_FLOOR, FPS_TUNING_MIN_POSITION, FPS_TUNING_MAX_POSITION, offsetof(FpsInteractionTuning, pickup.floor_y)},
    {FPS_TUNING_KEY_TRICK_DURATION, FPS_TUNING_MIN_DURATION, FPS_TUNING_MAX_DURATION, offsetof(FpsInteractionTuning, weapon_trick.duration_seconds)},
    {FPS_TUNING_KEY_TRICK_LIFT, FPS_TUNING_MIN_DISTANCE, FPS_TUNING_MAX_DISTANCE, offsetof(FpsInteractionTuning, weapon_trick.lift_height)},
    {FPS_TUNING_KEY_TRICK_TURNS, FPS_TUNING_MIN_TURNS, FPS_TUNING_MAX_TURNS, offsetof(FpsInteractionTuning, weapon_trick.spin_turns)},
    {FPS_TUNING_KEY_TRICK_RELAX, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, weapon_trick.relax_ratio)},
    {FPS_TUNING_KEY_TRICK_LIFT_R, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, weapon_trick.lift_ratio)},
    {FPS_TUNING_KEY_TRICK_SPIN_R, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, weapon_trick.spin_ratio)},
    {FPS_TUNING_KEY_TRICK_CATCH_R, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, weapon_trick.catch_ratio)},
    {FPS_TUNING_KEY_TRICK_SETTLE_R, FPS_TUNING_MIN_RATIO, FPS_TUNING_MAX_RATIO, offsetof(FpsInteractionTuning, weapon_trick.settle_ratio)},
    {FPS_TUNING_KEY_TRICK_WRIST, FPS_TUNING_MIN_ANGLE, FPS_TUNING_MAX_ANGLE, offsetof(FpsInteractionTuning, weapon_trick.wrist_pitch_degrees)}
};

static const FpsTuningU32Field U32_FIELDS[FPS_TUNING_U32_FIELD_COUNT] = {
    {FPS_TUNING_KEY_REQUIRED_SHOTS, FPS_TUNING_MIN_PARTICLES, FPS_TUNING_MAX_COUNT, offsetof(FpsInteractionTuning, tactical.required_shots)},
    {FPS_TUNING_KEY_GRENADE_DAMAGE, FPS_TUNING_MIN_DAMAGE, FPS_TUNING_MAX_DAMAGE, offsetof(FpsInteractionTuning, throwable.grenade_damage)},
    {FPS_TUNING_KEY_GRENADE_COUNT, FPS_TUNING_MIN_COUNT, FPS_TUNING_MAX_COUNT, offsetof(FpsInteractionTuning, throwable.initial_grenades)},
    {FPS_TUNING_KEY_FLASH_COUNT, FPS_TUNING_MIN_COUNT, FPS_TUNING_MAX_COUNT, offsetof(FpsInteractionTuning, throwable.initial_flashes)},
    {FPS_TUNING_KEY_GRENADE_PARTICLES, FPS_TUNING_MIN_PARTICLES, FPS_TUNING_MAX_PARTICLES, offsetof(FpsInteractionTuning, throwable.feedback.grenade_particle_count)},
    {FPS_TUNING_KEY_PICKUP_AMMO, FPS_TUNING_MIN_AMMO, FPS_TUNING_MAX_AMMO, offsetof(FpsInteractionTuning, pickup.ammo_amount)}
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
    for (uint32_t index = U32_ZERO; index < FPS_TUNING_U32_FIELD_COUNT; index += U32_ONE) {
        uint32_t value = *(const uint32_t *)(const void *)(bytes + U32_FIELDS[index].offset);
        if ((int64_t)value < U32_FIELDS[index].minimum || (int64_t)value > U32_FIELDS[index].maximum) {
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    if (fps_throwable_tuning_validate(&tuning->throwable) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    FpsEnergyState energy = {0};
    if (fps_energy_init(&energy, &tuning->energy) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (fps_gurney_geometry_tuning_validate(&tuning->gurney_mobility.geometry) != ENGINE_RESULT_OK) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    if (tuning->pickup.forward_offset >= tuning->pickup.reach_distance || tuning->pickup.forward_offset <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }
    float trick_sum = tuning->weapon_trick.relax_ratio + tuning->weapon_trick.lift_ratio +
        tuning->weapon_trick.spin_ratio + tuning->weapon_trick.catch_ratio + tuning->weapon_trick.settle_ratio;
    if (fabsf(trick_sum - FPS_F32_ONE) > FPS_THROWABLE_COLLISION_EPSILON) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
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
    for (uint32_t index = U32_ZERO; engine_result_is_ok(status) && index < FPS_TUNING_U32_FIELD_COUNT; index += U32_ONE) {
        int64_t value = I64_ZERO;
        status = config_store_get_int64(store, string_view_from_cstr(U32_FIELDS[index].key), &value);
        if (engine_result_is_ok(status) && value >= U32_FIELDS[index].minimum && value <= U32_FIELDS[index].maximum) {
            *(uint32_t *)(void *)(bytes + U32_FIELDS[index].offset) = (uint32_t)value;
        } else if (engine_result_is_ok(status)) {
            status = ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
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
