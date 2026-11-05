#ifndef GAME_FPS_WEAPON_PICKUPS_H
#define GAME_FPS_WEAPON_PICKUPS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_player.h"
#include "game/fps_weapon.h"
#include "game/fps_weapon_pickups_defs.h"

typedef struct FpsWeaponPickupTuning {
    float reach_distance;
    float cone_half_angle_degrees;
    float forward_offset;
    float lateral_spacing;
    float floor_y;
    uint32_t ammo_amount;
} FpsWeaponPickupTuning;

typedef struct FpsWeaponPickup {
    Vec3 position;
    uint32_t weapon_type;
    uint32_t current_mag;
    uint32_t ammo_amount;
    uint32_t generation;
    bool has_custom_mag;
    bool is_rock;
    bool is_active;
} FpsWeaponPickup;

typedef struct FpsWeaponPickupWorld {
    FpsWeaponPickupTuning tuning;
    FpsWeaponPickup items[FPS_WEAPON_PICKUP_CAPACITY];
} FpsWeaponPickupWorld;

ENGINE_NODISCARD EngineResult fps_weapon_pickups_init(
    FpsWeaponPickupWorld *world,
    const FpsWeaponPickupTuning *tuning,
    Vec3 player_spawn);

ENGINE_NODISCARD EngineResult fps_weapon_pickups_spawn_dropped(
    FpsWeaponPickupWorld *world,
    Vec3 position,
    uint32_t weapon_type,
    uint32_t current_mag,
    uint32_t reserve_ammo,
    uint32_t *out_index);

ENGINE_NODISCARD EngineResult fps_weapon_pickups_spawn_rock(
    FpsWeaponPickupWorld *world,
    Vec3 position,
    uint32_t *out_index);

ENGINE_NODISCARD EngineResult fps_weapon_pickups_evaluate(
    const FpsWeaponPickupWorld *world,
    const FpsWeaponInventory *inventory,
    const FpsPlayer *player,
    const FpsHospital *hospital,
    FpsInteractionFocus *out_focus);

ENGINE_NODISCARD EngineResult fps_weapon_pickups_revalidate(
    const FpsWeaponPickupWorld *world,
    const FpsPlayer *player,
    const FpsInteractionFocus *focus,
    bool *out_valid);

ENGINE_NODISCARD EngineResult fps_weapon_pickups_interact(
    FpsWeaponPickupWorld *world,
    FpsWeaponInventory *inventory,
    uint32_t pickup_index,
    uint32_t *out_result);

#endif
