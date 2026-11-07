#ifndef GAME_FPS_WEAPON_H
#define GAME_FPS_WEAPON_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_defs.h"
#include "game/fps_weapon_defs.h"
#include "game/fps_aim_defs.h"
#include "game/fps_scope_sway_defs.h"
#include "game/fps_melee.h"
#include "game/fps_recoil.h"
#include "game/fps_reload_state.h"
#include "game/fps_viewmodel_anim.h"
#include "game/fps_weapon_inspect.h"
#include "game/fps_weapon_settings.h"
#include "math/vec3.h"

typedef struct FpsWeaponSlot {
    uint32_t weapon_type;
    uint32_t current_mag;
    uint32_t reserve_ammo;
    float fire_timer;
    float reload_timer;
    bool is_reloading;
    bool is_unlocked;
    FpsReloadState reload;
} FpsWeaponSlot;

typedef struct FpsWeaponInventory {
    FpsWeaponSettings settings;
    FpsWeaponSlot slots[FPS_WEAPON_COUNT];
    uint32_t loadout[FPS_LOADOUT_FIREARM_CAPACITY];
    uint32_t active_loadout_slot;
    uint32_t active_slot;
    float recoil_kick;
    FpsRecoilState recoil;
    FpsMeleeState melee;
    FpsViewmodelAnimState vm_anim;
    FpsAimState aim;
    FpsScopeSwayState sway;
    FpsWeaponInspect inspect;
} FpsWeaponInventory;

typedef struct FpsWeaponFireRequest {
    float target_distance;
    bool is_behind_target;
} FpsWeaponFireRequest;

typedef struct FpsWeaponFireResult {
    uint32_t damage;
    uint32_t audio_event;
    bool is_backstab;
    bool fired;
} FpsWeaponFireResult;

ENGINE_NODISCARD EngineResult fps_weapon_inventory_init(
    FpsWeaponInventory *inventory, const FpsWeaponSettings *settings);

ENGINE_NODISCARD EngineResult fps_weapon_switch_slot(
    FpsWeaponInventory *inventory,
    uint32_t target_slot,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_weapon_loadout_get(
    const FpsWeaponInventory *inventory,
    uint32_t position,
    uint32_t *out_weapon_type);

ENGINE_NODISCARD EngineResult fps_weapon_switch_loadout_slot(
    FpsWeaponInventory *inventory,
    uint32_t loadout_slot,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_weapon_fire(
    FpsWeaponInventory *inventory,
    const FpsWeaponFireRequest *request,
    FpsWeaponFireResult *out_result);

ENGINE_NODISCARD EngineResult fps_weapon_reload(
    FpsWeaponInventory *inventory,
    uint32_t *out_audio_event);

ENGINE_NODISCARD EngineResult fps_weapon_cancel_attacks(
    FpsWeaponInventory *inventory);

ENGINE_NODISCARD EngineResult fps_weapon_update(
    FpsWeaponInventory *inventory,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_weapon_update_events(
    FpsWeaponInventory *inventory,
    float delta_time,
    FpsReloadEventBatch *out_events);

ENGINE_NODISCARD EngineResult fps_weapon_get_model_asset_path(
    const FpsWeaponInventory *inventory,
    const char **out_asset_path);

#endif
