#include "game/fps_save_slots.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "core/core_defs.h"
#include "core/sha256.h"

static const char *const s_slot_uris[FPS_SAVE_SLOT_COUNT] = {
    FPS_SAVE_URI_SLOT_0,
    FPS_SAVE_URI_SLOT_1,
    FPS_SAVE_URI_SLOT_2
};

static const char *const s_slot_baks[FPS_SAVE_SLOT_COUNT] = {
    FPS_SAVE_BAK_SLOT_0,
    FPS_SAVE_BAK_SLOT_1,
    FPS_SAVE_BAK_SLOT_2
};

static EngineResult compute_payload_hash(FpsSaveSlotPayload *payload)
{
    size_t hash_len = offsetof(FpsSaveSlotPayload, sha256);
    return sha256_compute(payload, hash_len, payload->sha256);
}

static bool verify_payload_hash(const FpsSaveSlotPayload *payload)
{
    uint8_t calculated[SHA256_DIGEST_SIZE_BYTES] = {0};
    size_t hash_len = offsetof(FpsSaveSlotPayload, sha256);
    if (sha256_compute(payload, hash_len, calculated) != ENGINE_RESULT_OK) {
        return false;
    }
    return memcmp(calculated, payload->sha256, SHA256_DIGEST_SIZE_BYTES) == (int)I32_ZERO;
}

static EngineResult read_raw_slot(const VfsContext *vfs, Allocator *allocator, const char *uri, FpsSaveSlotPayload *out_payload)
{
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    EngineResult res = vfs_context_read_entire_file(vfs, string_view_from_cstr(uri), allocator, &bytes, &size);
    if (res != ENGINE_RESULT_OK) { return res; }
    if (size != sizeof(FpsSaveSlotPayload)) {
        engine_result_ignore(allocator_free(allocator, bytes, size));
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    memcpy(out_payload, bytes, sizeof(FpsSaveSlotPayload));
    engine_result_ignore(allocator_free(allocator, bytes, size));
    if (out_payload->magic != FPS_SAVE_MAGIC || out_payload->version != FPS_SAVE_VERSION || !verify_payload_hash(out_payload)) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult read_slot_resilient(const VfsContext *vfs, Allocator *allocator, uint32_t slot_index, FpsSaveSlotPayload *out_payload)
{
    if (slot_index >= FPS_SAVE_SLOT_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    EngineResult res = read_raw_slot(vfs, allocator, s_slot_uris[slot_index], out_payload);
    if (res != ENGINE_RESULT_OK) { res = read_raw_slot(vfs, allocator, s_slot_baks[slot_index], out_payload); }
    return res;
}

EngineResult fps_save_slots_query(VfsContext *vfs, Allocator *allocator, uint32_t slot_index, FpsSaveSlotMeta *out_meta)
{
    if (vfs == NULL || allocator == NULL || out_meta == NULL || slot_index >= FPS_SAVE_SLOT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_meta, (int)BYTE_ZERO, sizeof(FpsSaveSlotMeta));
    out_meta->slot_index = slot_index;
    FpsSaveSlotPayload payload = {0};
    if (read_slot_resilient(vfs, allocator, slot_index, &payload) == ENGINE_RESULT_OK) {
        *out_meta = payload.meta;
        out_meta->is_occupied = true;
    } else {
        out_meta->is_occupied = false;
        snprintf(out_meta->location_name, sizeof(out_meta->location_name), FPS_SAVE_FMT_STR, FPS_SAVE_EMPTY_LOC);
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_save_slots_query_all(VfsContext *vfs, Allocator *allocator, FpsSaveSlotMeta out_slots[FPS_SAVE_SLOT_COUNT])
{
    if (vfs == NULL || allocator == NULL || out_slots == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t i = U32_ZERO; i < FPS_SAVE_SLOT_COUNT; ++i) {
        engine_result_ignore(fps_save_slots_query(vfs, allocator, i, &out_slots[i]));
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_save_slots_write(
    VfsContext *vfs, Allocator *allocator, uint32_t slot_index,
    const FpsGame *game, uint32_t playtime_seconds, const char *location_name)
{
    if (vfs == NULL || allocator == NULL || game == NULL || slot_index >= FPS_SAVE_SLOT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsSaveSlotPayload payload = {0};
    payload.magic = FPS_SAVE_MAGIC;
    payload.version = FPS_SAVE_VERSION;
    payload.meta.slot_index = slot_index;
    payload.meta.is_occupied = true;
    payload.meta.playtime_seconds = playtime_seconds;
    payload.meta.player_hp = (int32_t)game->player.health;
    payload.meta.player_armor = (int32_t)game->player.armor;
    payload.meta.player_cash = game->player.cash;
    payload.meta.kill_count = game->kill_count;
    payload.meta.score = game->score;
    const char *loc = (location_name != NULL) ? location_name : FPS_SAVE_DEFAULT_LOC;
    snprintf(payload.meta.location_name, sizeof(payload.meta.location_name), FPS_SAVE_FMT_STR, loc);
    payload.player_pos = game->player.position;
    payload.player_yaw = game->player.yaw_degrees;
    payload.player_pitch = game->player.pitch_degrees;
    payload.stance = game->player.stance;
    payload.active_weapon_slot = game->weapons.active_slot;
    memcpy(payload.throwable_inventory, game->throwables.inventory, sizeof(payload.throwable_inventory));
    payload.wave_spawned_mask = game->wave_spawned_mask;
    payload.active_room_index = game->hospital.active_room_index;
    payload.flashlight_enabled = game->flashlight_enabled;
    payload.equipment = game->equipment;
    payload.build_walls = game->build_walls;
    payload.weapon_pickups = game->weapon_pickups;
    payload.binoculars = game->binoculars;
    payload.monster_count = game->monster_count;
    memcpy(payload.monsters, game->monsters, sizeof(payload.monsters));
    payload.objectives = game->progression.objectives;
    payload.objectives.allocator = NULL;
    payload.tutorials = game->progression.tutorials;
    for (uint32_t w = U32_ZERO; w < FPS_WEAPON_COUNT; ++w) {
        payload.weapon_mags[w] = game->weapons.slots[w].current_mag;
        payload.weapon_ammo[w] = game->weapons.slots[w].reserve_ammo;
        if (game->weapons.slots[w].is_unlocked) {
            payload.weapons_owned_mask |= (U32_ONE << w);
        }
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; ++d) {
        if (game->hospital.doors[d].is_open) {
            payload.doors_opened_mask |= (U32_ONE << d);
        }
    }
    for (uint32_t r = U32_ZERO; r < FPS_ROOM_LIGHT_COUNT; ++r) {
        if (game->room_lights.is_broken[r]) { payload.room_lights_mask |= (U32_ONE << (r + FPS_ROOM_LIGHT_COUNT)); }
        if (fps_room_light_is_lit(&game->room_lights, r)) {
            payload.room_lights_mask |= (U32_ONE << r);
        }
    }
    EngineResult res = compute_payload_hash(&payload);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    ByteSpan span = {(const uint8_t *)&payload, sizeof(payload)};
    res = vfs_context_write_atomic(vfs, string_view_from_cstr(s_slot_uris[slot_index]), span);
    if (res == ENGINE_RESULT_OK) {
        engine_result_ignore(vfs_context_write_atomic(vfs, string_view_from_cstr(s_slot_baks[slot_index]), span));
    }
    return res;
}

EngineResult fps_save_slots_read(
    VfsContext *vfs,
    Allocator *allocator,
    uint32_t slot_index,
    FpsGame *game,
    uint32_t *out_playtime_seconds)
{
    if (vfs == NULL || allocator == NULL || game == NULL || slot_index >= FPS_SAVE_SLOT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    FpsSaveSlotPayload payload = {0};
    EngineResult res = read_slot_resilient(vfs, allocator, slot_index, &payload);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    game->player.position = payload.player_pos;
    game->player.yaw_degrees = payload.player_yaw;
    game->player.pitch_degrees = payload.player_pitch;
    game->player.stance = payload.stance;
    game->player.health = (uint32_t)payload.meta.player_hp;
    game->player.armor = (uint32_t)payload.meta.player_armor;
    game->player.cash = payload.meta.player_cash;
    game->kill_count = payload.meta.kill_count;
    game->score = payload.meta.score;
    game->elapsed_seconds = (float)payload.meta.playtime_seconds;
    game->weapons.active_slot = payload.active_weapon_slot < FPS_WEAPON_COUNT ? payload.active_weapon_slot : U32_ZERO;
    memcpy(game->throwables.inventory, payload.throwable_inventory, sizeof(game->throwables.inventory));
    game->wave_spawned_mask = payload.wave_spawned_mask;
    game->hospital.active_room_index = payload.active_room_index < FPS_HOSPITAL_ROOM_COUNT ? payload.active_room_index : U32_ZERO;
    game->flashlight_enabled = payload.flashlight_enabled;
    game->equipment = payload.equipment;
    game->build_walls = payload.build_walls;
    game->weapon_pickups = payload.weapon_pickups;
    game->binoculars = payload.binoculars;
    game->monster_count = payload.monster_count <= FPS_MONSTER_MAX_COUNT ? payload.monster_count : FPS_MONSTER_MAX_COUNT;
    memcpy(game->monsters, payload.monsters, sizeof(game->monsters));
    game->progression.objectives = payload.objectives;
    game->progression.objectives.allocator = game->allocator;
    game->progression.tutorials = payload.tutorials;
    for (uint32_t w = U32_ZERO; w < FPS_WEAPON_COUNT; ++w) {
        game->weapons.slots[w].current_mag = payload.weapon_mags[w];
        game->weapons.slots[w].reserve_ammo = payload.weapon_ammo[w];
        game->weapons.slots[w].is_unlocked = ((payload.weapons_owned_mask & (U32_ONE << w)) != U32_ZERO);
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; ++d) {
        bool open = ((payload.doors_opened_mask & (U32_ONE << d)) != U32_ZERO);
        game->hospital.doors[d].is_open = open;
        game->hospital.doors[d].current_angle_deg = open ? game->hospital.doors[d].open_angle_deg : FPS_F32_ZERO;
    }
    game->hospital.nav_revision += U32_ONE;
    for (uint32_t r = U32_ZERO; r < FPS_ROOM_LIGHT_COUNT; ++r) {
        game->room_lights.is_broken[r] = (payload.room_lights_mask & (U32_ONE << (r + FPS_ROOM_LIGHT_COUNT))) != U32_ZERO;
        bool lit = ((payload.room_lights_mask & (U32_ONE << r)) != U32_ZERO);
        engine_result_ignore(fps_room_light_set(&game->room_lights, r, lit));
    }
    if (out_playtime_seconds != NULL) {
        *out_playtime_seconds = payload.meta.playtime_seconds;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_save_slots_delete(
    VfsContext *vfs,
    uint32_t slot_index)
{
    if (vfs == NULL || slot_index >= FPS_SAVE_SLOT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ByteSpan empty = {NULL, SIZE_ZERO};
    engine_result_ignore(vfs_context_write_atomic(vfs, string_view_from_cstr(s_slot_uris[slot_index]), empty));
    engine_result_ignore(vfs_context_write_atomic(vfs, string_view_from_cstr(s_slot_baks[slot_index]), empty));
    return ENGINE_RESULT_OK;
}

bool fps_save_slots_has_any(
    VfsContext *vfs,
    Allocator *allocator)
{
    if (vfs == NULL || allocator == NULL) {
        return false;
    }
    for (uint32_t i = U32_ZERO; i < FPS_SAVE_SLOT_COUNT; ++i) {
        FpsSaveSlotMeta meta = {0};
        if (fps_save_slots_query(vfs, allocator, i, &meta) == ENGINE_RESULT_OK && meta.is_occupied) {
            return true;
        }
    }
    return false;
}

uint32_t fps_save_slots_latest_index(
    VfsContext *vfs,
    Allocator *allocator)
{
    if (vfs == NULL || allocator == NULL) {
        return FPS_SAVE_SLOT_INVALID;
    }
    uint32_t best_slot = FPS_SAVE_SLOT_INVALID;
    uint32_t max_time = U32_ZERO;
    for (uint32_t i = U32_ZERO; i < FPS_SAVE_SLOT_COUNT; ++i) {
        FpsSaveSlotMeta meta = {0};
        if (fps_save_slots_query(vfs, allocator, i, &meta) == ENGINE_RESULT_OK && meta.is_occupied) {
            if (best_slot == FPS_SAVE_SLOT_INVALID || meta.playtime_seconds >= max_time) {
                best_slot = i;
                max_time = meta.playtime_seconds;
            }
        }
    }
    return best_slot;
}
