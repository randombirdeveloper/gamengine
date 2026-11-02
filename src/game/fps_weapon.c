#include "game/fps_weapon.h"
#include <stddef.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_weapon_inventory_init(FpsWeaponInventory *inventory)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    inventory->active_slot = FPS_WEAPON_AK47;
    inventory->recoil_kick = FPS_F32_ZERO;

    FpsWeaponSlot *ak = &inventory->slots[FPS_WEAPON_AK47];
    ak->weapon_type = FPS_WEAPON_AK47;
    ak->current_mag = FPS_AK47_MAG_CAP;
    ak->reserve_ammo = FPS_RESERVE_AMMO_DEFAULT;
    ak->fire_timer = FPS_F32_ZERO;
    ak->reload_timer = FPS_F32_ZERO;
    ak->is_reloading = false;
    ak->is_unlocked = true;

    FpsWeaponSlot *p90 = &inventory->slots[FPS_WEAPON_P90];
    p90->weapon_type = FPS_WEAPON_P90;
    p90->current_mag = FPS_P90_MAG_CAP;
    p90->reserve_ammo = FPS_RESERVE_AMMO_DEFAULT;
    p90->fire_timer = FPS_F32_ZERO;
    p90->reload_timer = FPS_F32_ZERO;
    p90->is_reloading = false;
    p90->is_unlocked = true;

    FpsWeaponSlot *glock = &inventory->slots[FPS_WEAPON_GLOCK];
    glock->weapon_type = FPS_WEAPON_GLOCK;
    glock->current_mag = FPS_GLOCK_MAG_CAP;
    glock->reserve_ammo = FPS_RESERVE_AMMO_DEFAULT;
    glock->fire_timer = FPS_F32_ZERO;
    glock->reload_timer = FPS_F32_ZERO;
    glock->is_reloading = false;
    glock->is_unlocked = true;

    FpsWeaponSlot *knife = &inventory->slots[FPS_WEAPON_KNIFE];
    knife->weapon_type = FPS_WEAPON_KNIFE;
    knife->current_mag = FPS_INFINITE_KNIFE_AMMO;
    knife->reserve_ammo = FPS_INFINITE_KNIFE_AMMO;
    knife->fire_timer = FPS_F32_ZERO;
    knife->reload_timer = FPS_F32_ZERO;
    knife->is_reloading = false;
    knife->is_unlocked = true;

    FpsWeaponSlot *shotgun = &inventory->slots[FPS_WEAPON_SHOTGUN];
    shotgun->weapon_type = FPS_WEAPON_SHOTGUN;
    shotgun->current_mag = FPS_SHOTGUN_MAG_CAP;
    shotgun->reserve_ammo = FPS_SHOTGUN_RESERVE_DEFAULT;
    shotgun->fire_timer = FPS_F32_ZERO;
    shotgun->reload_timer = FPS_F32_ZERO;
    shotgun->is_reloading = false;
    shotgun->is_unlocked = true;

    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_switch_slot(
    FpsWeaponInventory *inventory,
    uint32_t target_slot,
    uint32_t *out_audio_event)
{
    if (inventory == NULL || target_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!inventory->slots[target_slot].is_unlocked) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (target_slot == inventory->active_slot) {
        if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_NONE; }
        return ENGINE_RESULT_OK;
    }
    inventory->slots[inventory->active_slot].is_reloading = false;
    inventory->slots[inventory->active_slot].reload_timer = FPS_F32_ZERO;
    inventory->active_slot = target_slot;

    if (out_audio_event != NULL) {
        *out_audio_event = (target_slot == FPS_WEAPON_KNIFE) ?
            FPS_AUDIO_EVENT_KNIFE_SLASH : FPS_AUDIO_EVENT_EQUIP;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_fire(
    FpsWeaponInventory *inventory,
    float target_distance,
    bool is_behind_target,
    uint32_t *out_damage,
    uint32_t *out_audio_event,
    bool *out_is_backstab)
{
    if (inventory == NULL || out_damage == NULL || out_audio_event == NULL || out_is_backstab == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_damage = FPS_U32_ZERO;
    *out_audio_event = FPS_AUDIO_EVENT_NONE;
    *out_is_backstab = false;

    FpsWeaponSlot *slot = &inventory->slots[inventory->active_slot];
    if (slot->is_reloading || slot->fire_timer > FPS_F32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    if (slot->weapon_type == FPS_WEAPON_KNIFE) {
        slot->fire_timer = FPS_KNIFE_FIRE_RATE;
        *out_audio_event = FPS_AUDIO_EVENT_KNIFE_SLASH;
        if (target_distance <= FPS_KNIFE_RANGE) {
            if (is_behind_target) {
                *out_damage = FPS_KNIFE_BACKSTAB_DAMAGE;
                *out_is_backstab = true;
                *out_audio_event = FPS_AUDIO_EVENT_KNIFE_HIT;
            } else {
                *out_damage = FPS_KNIFE_SLASH_DAMAGE;
                *out_audio_event = FPS_AUDIO_EVENT_KNIFE_HIT;
            }
        }
        return ENGINE_RESULT_OK;
    }

    if (slot->current_mag == FPS_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    slot->current_mag -= FPS_U32_ONE;

    if (slot->weapon_type == FPS_WEAPON_AK47) {
        slot->fire_timer = FPS_AK47_FIRE_RATE;
        inventory->recoil_kick += FPS_AK47_RECOIL;
        *out_damage = FPS_AK47_DAMAGE;
        *out_audio_event = FPS_AUDIO_EVENT_RIFLE_SHOT;
    } else if (slot->weapon_type == FPS_WEAPON_P90) {
        slot->fire_timer = FPS_P90_FIRE_RATE;
        inventory->recoil_kick += FPS_P90_RECOIL;
        *out_damage = FPS_P90_DAMAGE;
        *out_audio_event = FPS_AUDIO_EVENT_SMG_SHOT;
    } else if (slot->weapon_type == FPS_WEAPON_GLOCK) {
        slot->fire_timer = FPS_GLOCK_FIRE_RATE;
        inventory->recoil_kick += FPS_GLOCK_RECOIL;
        *out_damage = FPS_GLOCK_DAMAGE;
        *out_audio_event = FPS_AUDIO_EVENT_PISTOL_SHOT;
    } else if (slot->weapon_type == FPS_WEAPON_SHOTGUN) {
        slot->fire_timer = FPS_SHOTGUN_FIRE_RATE;
        inventory->recoil_kick += FPS_SHOTGUN_RECOIL;
        *out_damage = FPS_SHOTGUN_PELLET_DAMAGE * FPS_SHOTGUN_PELLET_COUNT;
        *out_audio_event = FPS_AUDIO_EVENT_RIFLE_SHOT;
    }

    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_reload(
    FpsWeaponInventory *inventory,
    uint32_t *out_audio_event)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsWeaponSlot *slot = &inventory->slots[inventory->active_slot];
    if (slot->weapon_type == FPS_WEAPON_KNIFE || slot->is_reloading || slot->reserve_ammo == FPS_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    uint32_t max_mag = (slot->weapon_type == FPS_WEAPON_AK47) ? FPS_AK47_MAG_CAP :
        (slot->weapon_type == FPS_WEAPON_P90 ? FPS_P90_MAG_CAP :
        (slot->weapon_type == FPS_WEAPON_GLOCK ? FPS_GLOCK_MAG_CAP : FPS_SHOTGUN_MAG_CAP));

    if (slot->current_mag >= max_mag) {
        return ENGINE_RESULT_OK;
    }

    slot->is_reloading = true;
    slot->reload_timer = (slot->weapon_type == FPS_WEAPON_AK47) ? FPS_AK47_RELOAD_TIME :
        (slot->weapon_type == FPS_WEAPON_P90 ? FPS_P90_RELOAD_TIME :
        (slot->weapon_type == FPS_WEAPON_GLOCK ? FPS_GLOCK_RELOAD_TIME : FPS_SHOTGUN_RELOAD_TIME));

    if (out_audio_event != NULL) {
        *out_audio_event = FPS_AUDIO_EVENT_RELOAD;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_update(
    FpsWeaponInventory *inventory,
    float delta_time)
{
    if (inventory == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    inventory->recoil_kick = math_max_f32(FPS_F32_ZERO, inventory->recoil_kick - delta_time * FPS_RECOIL_RECOVERY_SPEED);

    for (uint32_t idx = FPS_U32_ZERO; idx < FPS_WEAPON_COUNT; idx += FPS_U32_ONE) {
        FpsWeaponSlot *slot = &inventory->slots[idx];
        if (slot->fire_timer > FPS_F32_ZERO) {
            slot->fire_timer = math_max_f32(FPS_F32_ZERO, slot->fire_timer - delta_time);
        }
        if (slot->is_reloading) {
            slot->reload_timer -= delta_time;
            if (slot->reload_timer <= FPS_F32_ZERO) {
                slot->is_reloading = false;
                slot->reload_timer = FPS_F32_ZERO;
                uint32_t max_mag = (slot->weapon_type == FPS_WEAPON_AK47) ? FPS_AK47_MAG_CAP :
                    (slot->weapon_type == FPS_WEAPON_P90 ? FPS_P90_MAG_CAP :
                    (slot->weapon_type == FPS_WEAPON_GLOCK ? FPS_GLOCK_MAG_CAP : FPS_SHOTGUN_MAG_CAP));
                uint32_t needed = max_mag - slot->current_mag;
                uint32_t added = (slot->reserve_ammo < needed) ? slot->reserve_ammo : needed;
                slot->current_mag += added;
                slot->reserve_ammo -= added;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_get_model_asset_path(
    const FpsWeaponInventory *inventory,
    const char **out_asset_path)
{
    if (inventory == NULL || out_asset_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t active = inventory->active_slot;
    if (active == FPS_WEAPON_AK47) {
        *out_asset_path = FPS_PATH_AK47;
    } else if (active == FPS_WEAPON_P90) {
        *out_asset_path = FPS_PATH_P90;
    } else if (active == FPS_WEAPON_GLOCK) {
        *out_asset_path = FPS_PATH_GLOCK;
    } else if (active == FPS_WEAPON_KNIFE) {
        *out_asset_path = FPS_PATH_KNIFE;
    } else if (active == FPS_WEAPON_SHOTGUN) {
        *out_asset_path = FPS_PATH_SHOTGUN;
    } else {
        *out_asset_path = FPS_PATH_AK47;
    }
    return ENGINE_RESULT_OK;
}
