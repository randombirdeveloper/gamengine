#ifndef GAME_FPS_WEAPON_H
#define GAME_FPS_WEAPON_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "math/vec3.h"

typedef struct FpsWeaponSlot {
    uint32_t weapon_type;
    uint32_t current_mag;
    uint32_t reserve_ammo;
    float fire_timer;
    float reload_timer;
    bool is_reloading;
    bool is_unlocked;
} FpsWeaponSlot;

typedef struct FpsWeaponInventory {
    FpsWeaponSlot slots[FPS_WEAPON_COUNT];
    uint32_t active_slot;
    float recoil_kick;
} FpsWeaponInventory;

ENGINE_NODISCARD EngineResult fps_weapon_inventory_init(
    FpsWeaponInventory *inventory);

ENGINE_NODISCARD EngineResult fps_weapon_switch_slot(
    FpsWeaponInventory *inventory,
    uint32_t target_slot,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_weapon_fire(
    FpsWeaponInventory *inventory,
    float target_distance,
    bool is_behind_target,
    uint32_t *out_damage,
    uint32_t *out_audio_event,
    bool *out_is_backstab);

ENGINE_NODISCARD EngineResult fps_weapon_reload(
    FpsWeaponInventory *inventory,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_weapon_update(
    FpsWeaponInventory *inventory,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_weapon_get_model_asset_path(
    const FpsWeaponInventory *inventory,
    const char **out_asset_path);

#endif
