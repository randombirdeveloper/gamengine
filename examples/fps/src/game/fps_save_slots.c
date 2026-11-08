#include "game/fps_save_slots.h"
#include "game/fps_save_slot_state.h"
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

static bool verify_raw_hash(const uint8_t *bytes, size_t size)
{
    if (bytes == NULL || size < SHA256_DIGEST_SIZE_BYTES) { return false; }
    uint8_t calculated[SHA256_DIGEST_SIZE_BYTES] = {0};
    size_t hash_len = size - SHA256_DIGEST_SIZE_BYTES;
    if (sha256_compute(bytes, hash_len, calculated) != ENGINE_RESULT_OK) { return false; }
    return memcmp(calculated, bytes + hash_len, SHA256_DIGEST_SIZE_BYTES) == (int)I32_ZERO;
}

static EngineResult read_raw_slot(const VfsContext *vfs, Allocator *allocator, const char *uri, FpsSaveSlotPayload *out_payload)
{
    uint8_t *bytes = NULL;
    size_t size = SIZE_ZERO;
    EngineResult res = vfs_context_read_entire_file(vfs, string_view_from_cstr(uri), allocator, &bytes, &size);
    if (res != ENGINE_RESULT_OK) { return res; }
    size_t legacy_size = offsetof(FpsSaveSlotPayload, energy_current) + SHA256_DIGEST_SIZE_BYTES;
    if (size != sizeof(FpsSaveSlotPayload) && size != legacy_size) {
        engine_result_ignore(allocator_free(allocator, bytes, size));
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    if (size == legacy_size) {
        uint32_t magic = U32_ZERO;
        uint32_t version = U32_ZERO;
        memcpy(&magic, bytes, sizeof(magic));
        memcpy(&version, bytes + sizeof(magic), sizeof(version));
        if (magic != FPS_SAVE_MAGIC || version != FPS_SAVE_VERSION_LEGACY || !verify_raw_hash(bytes, size)) {
            engine_result_ignore(allocator_free(allocator, bytes, size));
            return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
        memset(out_payload, (int)BYTE_ZERO, sizeof(*out_payload));
        memcpy(out_payload, bytes, offsetof(FpsSaveSlotPayload, energy_current));
    } else {
        memcpy(out_payload, bytes, sizeof(FpsSaveSlotPayload));
    }
    engine_result_ignore(allocator_free(allocator, bytes, size));
    if (size == sizeof(FpsSaveSlotPayload) && (out_payload->magic != FPS_SAVE_MAGIC ||
        out_payload->version != FPS_SAVE_VERSION || !verify_payload_hash(out_payload))) {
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
    EngineResult capture_status = fps_save_slot_state_capture(game, &payload);
    if (capture_status != ENGINE_RESULT_OK) { return capture_status; }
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
    res = fps_save_slot_state_restore(game, &payload);
    if (res != ENGINE_RESULT_OK) { return res; }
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
