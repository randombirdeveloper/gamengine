#ifndef GAME_FPS_WEAPON_INSPECT_H
#define GAME_FPS_WEAPON_INSPECT_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_weapon_inspect_defs.h"
#include "math/quat.h"
#include "math/vec3.h"

typedef struct FpsWeaponInspectTuning {
    float windup_duration;
    float spin_duration;
    float catch_duration;
    float recover_duration;
    float max_spin_degrees;
    float lift_height;
    float roll_tilt_degrees;
} FpsWeaponInspectTuning;

typedef struct FpsWeaponInspect {
    uint32_t state;
    uint32_t weapon_type;
    float state_time;
    float total_time;
    FpsWeaponInspectTuning tuning;
    Vec3 base_offset;
    Quat base_rotation;
    Vec3 current_offset;
    Quat current_rotation;
    bool is_active;
} FpsWeaponInspect;

ENGINE_NODISCARD EngineResult fps_weapon_inspect_init(
    FpsWeaponInspect *inspect);

ENGINE_NODISCARD EngineResult fps_weapon_inspect_init_with_tuning(
    FpsWeaponInspect *inspect,
    const FpsWeaponInspectTuning *tuning);

ENGINE_NODISCARD EngineResult fps_weapon_inspect_start(
    FpsWeaponInspect *inspect,
    uint32_t weapon_type,
    Vec3 base_offset,
    Quat base_rotation);

ENGINE_NODISCARD EngineResult fps_weapon_inspect_interrupt(
    FpsWeaponInspect *inspect,
    uint32_t reason);

ENGINE_NODISCARD EngineResult fps_weapon_inspect_update(
    FpsWeaponInspect *inspect,
    Vec3 base_offset,
    Quat base_rotation,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_weapon_inspect_get_pose(
    const FpsWeaponInspect *inspect,
    Vec3 *out_offset,
    Quat *out_rotation);

bool fps_weapon_inspect_is_inspecting(
    const FpsWeaponInspect *inspect);

#endif
