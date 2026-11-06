#include "gameplay/game_save_manager.h"
#include <string.h>
#include "core/sha256.h"

ENGINE_NODISCARD EngineResult game_save_manager_compute_checksum(GameSaveData *data)
{
    if (data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t payload_len = offsetof(GameSaveData, checksum);
    return sha256_compute(data, payload_len, data->checksum);
}

ENGINE_NODISCARD bool game_save_manager_verify_checksum(const GameSaveData *data)
{
    if (data == NULL || data->magic != GAME_SAVE_MAGIC ||
        data->schema_version != GAME_SAVE_SCHEMA_VERSION) {
        return false;
    }
    size_t payload_len = offsetof(GameSaveData, checksum);
    uint8_t computed[SHA256_DIGEST_SIZE_BYTES];
    EngineResult res = sha256_compute(data, payload_len, computed);
    if (res != ENGINE_RESULT_OK) {
        return false;
    }
    return memcmp(data->checksum, computed, SHA256_DIGEST_SIZE_BYTES) == (int)GAME_SAVE_U32_ZERO;
}

ENGINE_NODISCARD EngineResult game_save_manager_save_checkpoint(
    VfsContext *vfs,
    Allocator *allocator,
    const GameSaveData *data)
{
    (void)allocator;
    if (vfs == NULL || data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    GameSaveData save_copy = *data;
    save_copy.magic = GAME_SAVE_MAGIC;
    save_copy.schema_version = GAME_SAVE_SCHEMA_VERSION;
    EngineResult hash_res = game_save_manager_compute_checksum(&save_copy);
    if (hash_res != ENGINE_RESULT_OK) {
        return hash_res;
    }

    uint8_t *old_bytes = NULL;
    size_t old_size = GAME_SAVE_SZ_ZERO;
    EngineResult read_res = vfs_context_read_entire_file(
        vfs, string_view_from_cstr(GAME_SAVE_PRIMARY_PATH), allocator, &old_bytes, &old_size);
    if (read_res == ENGINE_RESULT_OK && old_bytes != NULL) {
        if (old_size == sizeof(GameSaveData)) {
            ByteSpan bak_span = {
                .bytes = old_bytes,
                .length_bytes = old_size
            };
            engine_result_ignore(vfs_context_write_atomic(
                vfs, string_view_from_cstr(GAME_SAVE_BACKUP_PATH), bak_span));
        }
        engine_result_ignore(allocator_free(allocator, old_bytes, old_size));
    }

    ByteSpan primary_span = {
        .bytes = (const uint8_t *)&save_copy,
        .length_bytes = sizeof(GameSaveData)
    };
    return vfs_context_write_atomic(
        vfs, string_view_from_cstr(GAME_SAVE_PRIMARY_PATH), primary_span);
}

static bool try_load_slot(
    const VfsContext *vfs,
    Allocator *allocator,
    const char *path,
    GameSaveData *out_data)
{
    uint8_t *bytes = NULL;
    size_t size = GAME_SAVE_SZ_ZERO;
    EngineResult res = vfs_context_read_entire_file(
        vfs, string_view_from_cstr(path), allocator, &bytes, &size);
    if (res != ENGINE_RESULT_OK || bytes == NULL) {
        return false;
    }

    bool valid = false;
    if (size == sizeof(GameSaveData)) {
        GameSaveData loaded;
        memcpy(&loaded, bytes, sizeof(GameSaveData));
        if (game_save_manager_verify_checksum(&loaded)) {
            *out_data = loaded;
            valid = true;
        }
    }
    engine_result_ignore(allocator_free(allocator, bytes, size));
    return valid;
}

ENGINE_NODISCARD EngineResult game_save_manager_load(
    const VfsContext *vfs,
    Allocator *allocator,
    GameSaveData *out_data,
    GameSaveLoadStatus *out_status)
{
    if (vfs == NULL || allocator == NULL || out_data == NULL || out_status == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_status = GAME_SAVE_LOAD_NOT_FOUND;

    if (try_load_slot(vfs, allocator, GAME_SAVE_PRIMARY_PATH, out_data)) {
        *out_status = GAME_SAVE_LOAD_OK;
        return ENGINE_RESULT_OK;
    }

    if (try_load_slot(vfs, allocator, GAME_SAVE_BACKUP_PATH, out_data)) {
        *out_status = GAME_SAVE_LOAD_FROM_BACKUP;
        return ENGINE_RESULT_OK;
    }

    *out_status = GAME_SAVE_LOAD_CORRUPT;
    return ENGINE_RESULT_ERR_VFS_IO_FAILURE;
}
