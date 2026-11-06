#include "game/fps_weapon_pickups.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_surface_query.h"
#include "math/ray3.h"
#include "math/scalar_ops.h"

static const uint32_t PICKUP_TYPES[FPS_WEAPON_PICKUP_INITIAL_COUNT] = {
    FPS_WEAPON_AK47,
    FPS_WEAPON_P90,
    FPS_WEAPON_GLOCK,
    FPS_WEAPON_SHOTGUN,
    FPS_WEAPON_SNIPER
};

static bool tuning_valid(const FpsWeaponPickupTuning *tuning)
{
    return tuning != NULL && isfinite(tuning->reach_distance) && tuning->reach_distance > FPS_F32_ZERO &&
        isfinite(tuning->cone_half_angle_degrees) && tuning->cone_half_angle_degrees > FPS_F32_ZERO &&
        tuning->cone_half_angle_degrees < FPS_WEAPON_PICKUP_MAX_CONE_DEGREES &&
        isfinite(tuning->forward_offset) && tuning->forward_offset > FPS_F32_ZERO &&
        tuning->forward_offset < tuning->reach_distance &&
        isfinite(tuning->lateral_spacing) && tuning->lateral_spacing > FPS_F32_ZERO &&
        isfinite(tuning->floor_y) && tuning->ammo_amount > FPS_U32_ZERO;
}

EngineResult fps_weapon_pickups_init(
    FpsWeaponPickupWorld *world, const FpsWeaponPickupTuning *tuning, Vec3 player_spawn)
{
    if (world == NULL || !tuning_valid(tuning) || !isfinite(player_spawn.x) ||
        !isfinite(player_spawn.y) || !isfinite(player_spawn.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsWeaponPickupWorld initialized = {0};
    initialized.tuning = *tuning;
    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_PICKUP_INITIAL_COUNT; index += FPS_U32_ONE) {
        float centered = (float)index - (float)(FPS_WEAPON_PICKUP_INITIAL_COUNT - FPS_U32_ONE) * FPS_F32_HALF;
        uint32_t wtype = PICKUP_TYPES[index];
        uint32_t mag = (wtype == FPS_WEAPON_SNIPER) ? FPS_SNIPER_PICKUP_MAG : tuning->ammo_amount;
        uint32_t reserve = (wtype == FPS_WEAPON_SNIPER) ? FPS_SNIPER_PICKUP_RESERVE : tuning->ammo_amount;
        initialized.items[index] = (FpsWeaponPickup){
            .position = vec3_create(player_spawn.x + centered * tuning->lateral_spacing, tuning->floor_y, player_spawn.z + tuning->forward_offset),
            .weapon_type = wtype, .ammo_amount = reserve, .current_mag = mag,
            .generation = FPS_WEAPON_PICKUP_GENERATION, .has_custom_mag = true, .is_active = true};
    }
    for (uint32_t r = FPS_U32_ZERO; r < FPS_ROCK_PICKUP_INITIAL_COUNT; r += FPS_U32_ONE) {
        uint32_t slot_idx = FPS_ROCK_PICKUP_START_SLOT + r;
        if (slot_idx >= FPS_WEAPON_PICKUP_CAPACITY) { break; }
        float side = (r % FPS_ROCK_PICKUP_SIDE_DIVISOR == FPS_U32_ZERO) ? -FPS_ROCK_PICKUP_OFFSET_X : FPS_ROCK_PICKUP_OFFSET_X;
        initialized.items[slot_idx] = (FpsWeaponPickup){
            .position = vec3_create(player_spawn.x + side, tuning->floor_y,
                player_spawn.z + tuning->forward_offset + FPS_ROCK_PICKUP_OFFSET_Z + (float)(r / FPS_ROCK_PICKUP_SIDE_DIVISOR) * FPS_ROCK_PICKUP_ROOM_STEP_Z),
            .ammo_amount = FPS_U32_ONE, .generation = FPS_WEAPON_PICKUP_GENERATION,
            .is_rock = true, .is_active = true};
    }
    *world = initialized;
    return ENGINE_RESULT_OK;
}

static bool find_free_pickup_slot(const FpsWeaponPickupWorld *world, uint32_t *out_target)
{
    for (uint32_t idx = FPS_WEAPON_PICKUP_INITIAL_COUNT; idx < FPS_WEAPON_PICKUP_CAPACITY; idx += FPS_U32_ONE) {
        if (!world->items[idx].is_active) { *out_target = idx; return true; }
    }
    for (uint32_t idx = FPS_U32_ZERO; idx < FPS_WEAPON_PICKUP_INITIAL_COUNT; idx += FPS_U32_ONE) {
        if (!world->items[idx].is_active) { *out_target = idx; return true; }
    }
    return false;
}

EngineResult fps_weapon_pickups_spawn_dropped(
    FpsWeaponPickupWorld *world, Vec3 position, uint32_t weapon_type,
    uint32_t current_mag, uint32_t reserve_ammo, uint32_t *out_index)
{
    if (world == NULL || weapon_type >= FPS_WEAPON_COUNT || weapon_type == FPS_WEAPON_KNIFE ||
        !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t target = FPS_WEAPON_PICKUP_CAPACITY;
    if (!find_free_pickup_slot(world, &target)) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    uint32_t prev_gen = world->items[target].generation;
    uint32_t next_gen = prev_gen == UINT32_MAX ? FPS_WEAPON_PICKUP_GENERATION : prev_gen + FPS_U32_ONE;
    FpsWeaponPickup dropped = {0};
    dropped.position = position;
    dropped.weapon_type = weapon_type;
    dropped.current_mag = current_mag;
    dropped.ammo_amount = reserve_ammo;
    dropped.generation = next_gen;
    dropped.has_custom_mag = true;
    dropped.is_active = true;
    world->items[target] = dropped;
    if (out_index != NULL) { *out_index = target; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_pickups_spawn_rock(
    FpsWeaponPickupWorld *world, Vec3 position, uint32_t *out_index)
{
    if (world == NULL || !isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t target = FPS_WEAPON_PICKUP_CAPACITY;
    if (!find_free_pickup_slot(world, &target)) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
    uint32_t prev_gen = world->items[target].generation;
    uint32_t next_gen = prev_gen == UINT32_MAX ? FPS_WEAPON_PICKUP_GENERATION : prev_gen + FPS_U32_ONE;
    FpsWeaponPickup rock = {0};
    rock.position = position;
    rock.ammo_amount = FPS_U32_ONE;
    rock.generation = next_gen;
    rock.is_rock = true;
    rock.is_active = true;
    world->items[target] = rock;
    if (out_index != NULL) { *out_index = target; }
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_pickups_evaluate(
    const FpsWeaponPickupWorld *world, const FpsWeaponInventory *inventory,
    const FpsPlayer *player, const FpsHospital *hospital, FpsInteractionFocus *out_focus)
{
    if (world == NULL || inventory == NULL || player == NULL || hospital == NULL || out_focus == NULL ||
        !tuning_valid(&world->tuning)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsInteractionFocus focus = {0};
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    Quat view = quat_from_euler(math_deg_to_rad_f32(player->pitch_degrees),
        math_deg_to_rad_f32(player->yaw_degrees), FPS_F32_ZERO);
    Vec3 forward = quat_rotate_vec3(view, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    float cone_cos = cosf(math_deg_to_rad_f32(world->tuning.cone_half_angle_degrees));
    float best_distance = world->tuning.reach_distance;
    uint32_t best_index = FPS_WEAPON_PICKUP_CAPACITY;
    float best_score = FPS_F32_ZERO;

    for (uint32_t index = FPS_U32_ZERO; index < FPS_WEAPON_PICKUP_CAPACITY; index += FPS_U32_ONE) {
        const FpsWeaponPickup *pickup = &world->items[index];
        if (!pickup->is_active || (!pickup->is_rock && pickup->weapon_type >= FPS_WEAPON_COUNT)) { continue; }
        Vec3 delta = vec3_sub(pickup->position, eye);
        float distance = vec3_length(delta);
        if (distance <= FPS_F32_ZERO || distance > best_distance) { continue; }
        Vec3 direction = vec3_scale(delta, FPS_F32_ONE / distance);
        float dot_val = vec3_dot(forward, direction);
        Vec3 horiz_delta = vec3_create(pickup->position.x - eye.x, FPS_F32_ZERO, pickup->position.z - eye.z);
        float horiz_dist = vec3_length(horiz_delta);
        Vec3 horiz_fwd = vec3_normalize(vec3_create(forward.x, FPS_F32_ZERO, forward.z));
        float horiz_dot = (horiz_dist > FPS_F32_ZERO) ? vec3_dot(horiz_fwd, vec3_scale(horiz_delta, FPS_F32_ONE / horiz_dist)) : FPS_F32_ONE;
        if (dot_val < cone_cos && horiz_dot < cone_cos) { continue; }
        FpsSurfaceHit hit = {0};
        EngineResult status = fps_surface_query_ray(hospital, ray3_create(eye, direction), distance, &hit);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (hit.hit && hit.distance + FPS_WEAPON_PICKUP_LOS_EPSILON < distance) { continue; }
        float eff_dot = math_max_f32(dot_val, horiz_dot);
        float score = distance + acosf(math_clamp_f32(eff_dot, -FPS_F32_ONE, FPS_F32_ONE)) * FPS_INTERACT_ANGLE_WEIGHT;
        if (best_index == FPS_WEAPON_PICKUP_CAPACITY || score < best_score) {
            best_distance = distance;
            best_index = index;
            best_score = score;
        }
    }

    if (best_index < FPS_WEAPON_PICKUP_CAPACITY) {
        const FpsWeaponPickup *pickup = &world->items[best_index];
        focus.has_focus = true;
        focus.target_kind = FPS_FOCUS_TARGET_WEAPON_PICKUP;
        focus.target_index = best_index;
        focus.target_generation = pickup->generation;
        focus.persistent_id = FPS_WEAPON_PICKUP_PERSISTENT_BASE + best_index;
        if (pickup->is_rock) {
            focus.action_kind = FPS_INTERACT_ACTION_ROCK_PICKUP;
            focus.reason_code = FPS_INTERACT_REASON_OK;
            focus.is_available = true;
        } else {
            const FpsWeaponSlot *slot = &inventory->slots[pickup->weapon_type];
            const FpsWeaponProfile *profile = &inventory->settings.weapons[pickup->weapon_type];
            if (!slot->is_unlocked) {
                focus.action_kind = FPS_INTERACT_ACTION_WEAPON_PICKUP;
                focus.reason_code = FPS_INTERACT_REASON_OK;
                focus.is_available = true;
            } else if (slot->reserve_ammo < profile->reserve_ammo) {
                focus.action_kind = FPS_INTERACT_ACTION_AMMO_PICKUP;
                focus.reason_code = FPS_INTERACT_REASON_OK;
                focus.is_available = true;
            } else {
                focus.action_kind = FPS_INTERACT_ACTION_AMMO_FULL;
                focus.reason_code = FPS_INTERACT_REASON_OCCUPIED;
                focus.is_available = false;
            }
        }
        focus.target_point = pickup->position;
        focus.distance = best_distance;
        focus.score = best_score;
        focus.linger_timer = FPS_INTERACT_DEFAULT_LINGER_SEC;
    }
    *out_focus = focus;
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_pickups_revalidate(
    const FpsWeaponPickupWorld *world, const FpsPlayer *player,
    const FpsInteractionFocus *focus, bool *out_valid)
{
    if (world == NULL || player == NULL || focus == NULL || out_valid == NULL ||
        focus->target_index >= FPS_WEAPON_PICKUP_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_valid = false;
    const FpsWeaponPickup *pickup = &world->items[focus->target_index];
    if (!pickup->is_active || pickup->generation != focus->target_generation) {
        return ENGINE_RESULT_OK;
    }
    float reach = world->tuning.reach_distance + FPS_INTERACT_DEFAULT_HYSTERESIS;
    float dist = vec3_distance(player->position, pickup->position);
    *out_valid = (dist <= reach);
    return ENGINE_RESULT_OK;
}

EngineResult fps_weapon_pickups_interact(
    FpsWeaponPickupWorld *world, FpsWeaponInventory *inventory, uint32_t pickup_index,
    uint32_t *out_result)
{
    if (world == NULL || inventory == NULL || out_result == NULL || pickup_index >= FPS_WEAPON_PICKUP_CAPACITY) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_result = FPS_PICKUP_RESULT_NONE;
    FpsWeaponPickup *pickup = &world->items[pickup_index];
    if (!pickup->is_active) { return ENGINE_RESULT_OK; }
    if (pickup->is_rock) {
        pickup->is_active = false;
        *out_result = FPS_PICKUP_RESULT_ROCK;
        return ENGINE_RESULT_OK;
    }
    if (pickup->weapon_type >= FPS_WEAPON_COUNT) { return ENGINE_RESULT_OK; }
    FpsWeaponSlot *slot = &inventory->slots[pickup->weapon_type];
    const FpsWeaponProfile *profile = &inventory->settings.weapons[pickup->weapon_type];

    if (!slot->is_unlocked) {
        FpsWeaponPickup picked = *pickup;
        pickup->is_active = false;
        engine_result_ignore(fps_weapon_cancel_attacks(inventory));
        uint32_t victim = FPS_LOADOUT_SLOT_PRIMARY;
        uint32_t drop_type = FPS_WEAPON_COUNT;
        if (inventory->loadout[FPS_LOADOUT_SLOT_PRIMARY] == FPS_WEAPON_COUNT) {
            victim = FPS_LOADOUT_SLOT_PRIMARY;
        } else if (inventory->loadout[FPS_LOADOUT_SLOT_SECONDARY] == FPS_WEAPON_COUNT) {
            victim = FPS_LOADOUT_SLOT_SECONDARY;
        } else {
            victim = (inventory->active_slot == inventory->loadout[FPS_LOADOUT_SLOT_SECONDARY]) ?
                FPS_LOADOUT_SLOT_SECONDARY : FPS_LOADOUT_SLOT_PRIMARY;
            drop_type = inventory->loadout[victim];
        }
        if (drop_type < FPS_WEAPON_COUNT && drop_type != FPS_WEAPON_KNIFE) {
            FpsWeaponSlot *drop_slot = &inventory->slots[drop_type];
            engine_result_ignore(fps_reload_state_cancel(&drop_slot->reload));
            uint32_t drop_idx = FPS_WEAPON_PICKUP_CAPACITY;
            EngineResult drop_res = fps_weapon_pickups_spawn_dropped(
                world, picked.position, drop_type, drop_slot->current_mag, drop_slot->reserve_ammo, &drop_idx);
            if (drop_res == ENGINE_RESULT_OK) {
                *drop_slot = (FpsWeaponSlot){.weapon_type = drop_type};
            }
        }
        inventory->loadout[victim] = picked.weapon_type;
        inventory->active_loadout_slot = victim;
        inventory->active_slot = picked.weapon_type;
        slot->is_unlocked = true;
        uint32_t mag_val = picked.has_custom_mag ? picked.current_mag : profile->magazine_capacity;
        slot->current_mag = mag_val < profile->magazine_capacity ? mag_val : profile->magazine_capacity;
        slot->reserve_ammo = picked.ammo_amount < profile->reserve_ammo ? picked.ammo_amount : profile->reserve_ammo;
        slot->is_reloading = false;
        slot->reload_timer = FPS_F32_ZERO;
        engine_result_ignore(fps_reload_state_cancel(&slot->reload));
        inventory->active_slot = picked.weapon_type;
        *out_result = FPS_PICKUP_RESULT_UNLOCKED;
        return ENGINE_RESULT_OK;
    }

    uint32_t room = profile->reserve_ammo > slot->reserve_ammo ? profile->reserve_ammo - slot->reserve_ammo : FPS_U32_ZERO;
    if (room == FPS_U32_ZERO) {
        *out_result = FPS_PICKUP_RESULT_FULL;
        return ENGINE_RESULT_OK;
    }

    uint32_t transfer = pickup->ammo_amount < room ? pickup->ammo_amount : room;
    slot->reserve_ammo += transfer;
    pickup->is_active = false;
    *out_result = FPS_PICKUP_RESULT_AMMO;
    return ENGINE_RESULT_OK;
}
