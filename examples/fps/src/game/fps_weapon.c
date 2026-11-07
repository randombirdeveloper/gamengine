#include "game/fps_weapon.h"
#include <stddef.h>
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_aim.h"
#include "game/fps_aim_modifiers.h"
#include "game/fps_recoil.h"
#include "game/fps_weapon_defs.h"
#include "math/scalar_ops.h"

EngineResult fps_weapon_inventory_init(FpsWeaponInventory *inventory, const FpsWeaponSettings *settings)
{
    if (inventory == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult status = fps_weapon_settings_validate(settings);
    if (status != ENGINE_RESULT_OK) { return status; }
    FpsWeaponInventory initialized = {0};
    initialized.settings = *settings;
    initialized.loadout[FPS_LOADOUT_SLOT_PRIMARY] = FPS_WEAPON_AK47;
    initialized.loadout[FPS_LOADOUT_SLOT_SECONDARY] = FPS_WEAPON_P90;
    initialized.active_loadout_slot = FPS_LOADOUT_SLOT_PRIMARY;
    initialized.active_slot = FPS_WEAPON_AK47;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_COUNT; index += FPS_U32_ONE) {
        FpsWeaponSlot *slot = &initialized.slots[index];
        slot->weapon_type = index;
        slot->current_mag = settings->weapons[index].magazine_capacity;
        slot->reserve_ammo = settings->weapons[index].reserve_ammo;
        slot->is_unlocked = true;
        const FpsReloadTimeline *timeline = index == FPS_WEAPON_SHOTGUN ? &settings->tube_reload : &settings->magazine_reload;
        EngineResult reload_status = fps_reload_state_init(&slot->reload, index, timeline);
        if (reload_status != ENGINE_RESULT_OK) { return reload_status; }
    }
    engine_result_ignore(fps_recoil_init(&initialized.recoil));
    engine_result_ignore(fps_melee_init(&initialized.melee));
    engine_result_ignore(fps_viewmodel_anim_init(&initialized.vm_anim));
    engine_result_ignore(fps_aim_state_init(&initialized.aim));
    engine_result_ignore(fps_weapon_inspect_init(&initialized.inspect));
    initialized.sway = (FpsScopeSwayState)CORE_ZERO_INIT;
    *inventory = initialized;
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_switch_slot(
    FpsWeaponInventory *inventory,
    uint32_t target_slot,
    uint32_t *out_audio_event)
{
    if (inventory == NULL || inventory->active_slot >= FPS_WEAPON_COUNT || target_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!inventory->slots[target_slot].is_unlocked) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (target_slot == inventory->active_slot) {
        if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_NONE; }
        return ENGINE_RESULT_OK;
    }
    engine_result_ignore(fps_melee_cancel(&inventory->melee));
    engine_result_ignore(fps_weapon_inspect_interrupt(&inventory->inspect, FPS_INSPECT_INTERRUPT_SWAP));
    engine_result_ignore(fps_reload_state_cancel(&inventory->slots[inventory->active_slot].reload));
    inventory->slots[inventory->active_slot].is_reloading = false;
    inventory->slots[inventory->active_slot].reload_timer = FPS_F32_ZERO;
    engine_result_ignore(fps_recoil_reset(&inventory->recoil));
    inventory->recoil_kick = FPS_F32_ZERO;
    engine_result_ignore(fps_aim_state_reset(&inventory->aim));
    inventory->sway = (FpsScopeSwayState)CORE_ZERO_INIT;
    inventory->active_slot = target_slot;
    if (target_slot == inventory->loadout[FPS_LOADOUT_SLOT_PRIMARY]) {
        inventory->active_loadout_slot = FPS_LOADOUT_SLOT_PRIMARY;
    } else if (target_slot == inventory->loadout[FPS_LOADOUT_SLOT_SECONDARY]) {
        inventory->active_loadout_slot = FPS_LOADOUT_SLOT_SECONDARY;
    } else if (target_slot == FPS_WEAPON_KNIFE) {
        inventory->active_loadout_slot = FPS_LOADOUT_SLOT_KNIFE;
    }
    engine_result_ignore(fps_viewmodel_anim_play(&inventory->vm_anim, FPS_VM_ANIM_STATE_EQUIP, target_slot, FPS_VM_EQUIP_DURATION_DEFAULT));

    if (out_audio_event != NULL) {
        *out_audio_event = FPS_AUDIO_EVENT_EQUIP;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_fire(FpsWeaponInventory *inventory, const FpsWeaponFireRequest *request, FpsWeaponFireResult *out_result)
{
    if (inventory == NULL || request == NULL || out_result == NULL || inventory->active_slot >= FPS_WEAPON_COUNT ||
        !isfinite(request->target_distance) || request->target_distance < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_result = (FpsWeaponFireResult)CORE_ZERO_INIT;
    FpsWeaponSlot *slot = &inventory->slots[inventory->active_slot];
    const FpsWeaponProfile *profile = &inventory->settings.weapons[inventory->active_slot];
    if (slot->is_reloading || slot->fire_timer > FPS_F32_ZERO) { return ENGINE_RESULT_OK; }
    bool knife = inventory->active_slot == FPS_WEAPON_KNIFE;
    if (!knife && (!slot->reload.has_magazine || slot->current_mag == FPS_U32_ZERO)) { return ENGINE_RESULT_OK; }
    engine_result_ignore(fps_weapon_inspect_interrupt(&inventory->inspect, FPS_INSPECT_INTERRUPT_FIRE));
    slot->fire_timer = profile->fire_interval_seconds;
    out_result->fired = true;
    if (knife) {
        engine_result_ignore(fps_melee_start_attack(&inventory->melee, &out_result->audio_event));
        engine_result_ignore(fps_viewmodel_anim_play(&inventory->vm_anim, FPS_VM_ANIM_STATE_SWING,
            FPS_WEAPON_KNIFE, profile->fire_interval_seconds));
        if (request->target_distance <= profile->range) {
            out_result->damage = request->is_behind_target ? profile->backstab_damage : profile->damage;
            out_result->is_backstab = request->is_behind_target;
            out_result->audio_event = FPS_AUDIO_EVENT_KNIFE_HIT;
        }
        return ENGINE_RESULT_OK;
    }
    engine_result_ignore(fps_viewmodel_anim_play(&inventory->vm_anim, FPS_VM_ANIM_STATE_FIRE,
        inventory->active_slot, FPS_VM_FIRE_DURATION_DEFAULT));
    slot->current_mag -= FPS_U32_ONE;
    FpsAimWeaponScope scope = {0};
    FpsAimModifiers mods = {.kick_multiplier = FPS_F32_ONE};
    if (fps_aim_get_default_weapon_scope(inventory->active_slot, &scope) == ENGINE_RESULT_OK) {
        engine_result_ignore(fps_aim_modifiers_calculate(&inventory->aim, &scope, FPS_F32_ZERO, FPS_F32_ONE, &mods));
    }
    inventory->recoil_kick += profile->recoil_pitch_degrees * mods.kick_multiplier;
    out_result->damage = profile->damage * profile->pellet_count;
    static const uint32_t events[] = {FPS_AUDIO_EVENT_RIFLE_SHOT, FPS_AUDIO_EVENT_SMG_SHOT,
        FPS_AUDIO_EVENT_PISTOL_SHOT, FPS_AUDIO_EVENT_KNIFE_SLASH, FPS_AUDIO_EVENT_RIFLE_SHOT, FPS_AUDIO_EVENT_SNIPER_SHOT};
    out_result->audio_event = events[inventory->active_slot];
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_reload(
    FpsWeaponInventory *inventory,
    uint32_t *out_audio_event)
{
    if (inventory == NULL || inventory->active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (out_audio_event != NULL) { *out_audio_event = FPS_AUDIO_EVENT_NONE; }
    FpsWeaponSlot *slot = &inventory->slots[inventory->active_slot];
    if (slot->weapon_type == FPS_WEAPON_KNIFE || slot->is_reloading || slot->reserve_ammo == FPS_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    uint32_t max_mag = inventory->settings.weapons[inventory->active_slot].magazine_capacity;

    if (slot->current_mag >= max_mag) {
        return ENGINE_RESULT_OK;
    }
    engine_result_ignore(fps_weapon_inspect_interrupt(&inventory->inspect, FPS_INSPECT_INTERRUPT_RELOAD));
    EngineResult status = fps_reload_state_start(&slot->reload, inventory->active_slot,
        slot->current_mag, max_mag, slot->reserve_ammo, out_audio_event);
    if (status != ENGINE_RESULT_OK) { return status; }
    slot->is_reloading = slot->reload.is_reloading;
    slot->reload_timer = slot->reload.timeline.duration;
    if (slot->reload.reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE) {
        slot->reload_timer = slot->reload.timeline.stages[FPS_RELOAD_STAGE_LOWER] +
            (float)slot->reload.shells_to_insert * slot->reload.timeline.stages[FPS_RELOAD_STAGE_INSERT] +
            slot->reload.timeline.stages[FPS_RELOAD_STAGE_READY];
    }
    engine_result_ignore(fps_viewmodel_anim_play(&inventory->vm_anim, FPS_VM_ANIM_STATE_RELOAD,
        inventory->active_slot, slot->reload_timer));

    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_cancel_attacks(
    FpsWeaponInventory *inventory)
{
    if (inventory == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    engine_result_ignore(fps_melee_cancel(&inventory->melee));
    engine_result_ignore(fps_weapon_inspect_interrupt(&inventory->inspect, FPS_INSPECT_INTERRUPT_SWAP));
    engine_result_ignore(fps_viewmodel_anim_cancel(&inventory->vm_anim));
    FpsWeaponSlot *slot = &inventory->slots[inventory->active_slot];
    engine_result_ignore(fps_reload_state_cancel(&slot->reload));
    slot->is_reloading = false;
    slot->reload_timer = FPS_F32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_update_events(
    FpsWeaponInventory *inventory,
    float delta_time,
    FpsReloadEventBatch *out_events)
{
    if (inventory == NULL || inventory->active_slot >= FPS_WEAPON_COUNT ||
        out_events == NULL || !isfinite(delta_time) || delta_time <= FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsReloadEventBatch batch = {0};
    *out_events = batch;
    engine_result_ignore(fps_weapon_inspect_update(&inventory->inspect, vec3_zero(), quat_identity(), delta_time));
    if (inventory->vm_anim.state != FPS_VM_ANIM_STATE_RELOAD) {
        EngineResult animation_status = fps_viewmodel_anim_update(&inventory->vm_anim, delta_time);
        if (animation_status != ENGINE_RESULT_OK) { return animation_status; }
    }
    const FpsWeaponProfile *profile = &inventory->settings.weapons[inventory->active_slot];
    engine_result_ignore(fps_recoil_update(&inventory->recoil, profile, delta_time));
    inventory->recoil_kick = inventory->recoil.pitch_degrees;

    for (uint32_t idx = FPS_U32_ZERO; idx < FPS_WEAPON_COUNT; idx += FPS_U32_ONE) {
        FpsWeaponSlot *slot = &inventory->slots[idx];
        if (slot->fire_timer > FPS_F32_ZERO) {
            slot->fire_timer = math_max_f32(FPS_F32_ZERO, slot->fire_timer - delta_time);
        }
        if (slot->reload.is_reloading) {
            uint32_t max_mag = inventory->settings.weapons[idx].magazine_capacity;
            FpsReloadEventBatch slot_events = {0};
            EngineResult status = fps_reload_state_step(&slot->reload, delta_time,
                &slot->current_mag, &slot->reserve_ammo, max_mag, &slot_events);
            if (status != ENGINE_RESULT_OK) { return status; }
            slot->is_reloading = slot->reload.is_reloading;
            if (idx == inventory->active_slot) {
                inventory->vm_anim.anim_time = slot->reload.elapsed;
                if (!slot->is_reloading) { engine_result_ignore(fps_viewmodel_anim_cancel(&inventory->vm_anim)); }
                *out_events = slot_events;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_update(
    FpsWeaponInventory *inventory,
    float delta_time)
{
    FpsReloadEventBatch dummy_events = {0};
    return fps_weapon_update_events(inventory, delta_time, &dummy_events);
}

EngineResult fps_weapon_get_model_asset_path(
    const FpsWeaponInventory *inventory,
    const char **out_asset_path)
{
    if (inventory == NULL || inventory->active_slot >= FPS_WEAPON_COUNT || out_asset_path == NULL) {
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
    } else if (active == FPS_WEAPON_SNIPER) {
        *out_asset_path = FPS_PATH_SNIPER;
    } else {
        *out_asset_path = FPS_PATH_AK47;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_loadout_get(
    const FpsWeaponInventory *inventory,
    uint32_t position,
    uint32_t *out_weapon_type)
{
    if (inventory == NULL || out_weapon_type == NULL || position >= FPS_LOADOUT_FIREARM_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_weapon_type = inventory->loadout[position];
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_switch_loadout_slot(
    FpsWeaponInventory *inventory,
    uint32_t loadout_slot,
    uint32_t *out_audio_event)
{
    if (inventory == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (loadout_slot == FPS_LOADOUT_SLOT_KNIFE) {
        return fps_weapon_switch_slot(inventory, FPS_WEAPON_KNIFE, out_audio_event);
    }
    if (loadout_slot >= FPS_LOADOUT_FIREARM_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t target_weapon = inventory->loadout[loadout_slot];
    if (target_weapon >= FPS_WEAPON_COUNT || !inventory->slots[target_weapon].is_unlocked) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return fps_weapon_switch_slot(inventory, target_weapon, out_audio_event);
}
