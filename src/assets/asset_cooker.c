#include "assets/asset_cooker.h"
#include <string.h>
#include "core/core_defs.h"

ENGINE_NODISCARD EngineResult asset_cooker_init(
    AssetCooker *cooker,
    Allocator *allocator)
{
    if (cooker == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(cooker, (int)ASSET_COOKER_U32_ZERO, sizeof(AssetCooker));
    cooker->allocator = allocator;
    cooker->entry_count = ASSET_COOKER_SIZE_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_cooker_add_entry(
    AssetCooker *cooker,
    StringView relative_path,
    const uint8_t *data,
    size_t data_size)
{
    if (cooker == NULL || relative_path.bytes == NULL || relative_path.length_bytes == ASSET_COOKER_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (relative_path.length_bytes >= ASSET_COOKER_MAX_PATH_BYTES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (cooker->entry_count >= ASSET_COOKER_MAX_ENTRIES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    AssetCookerEntry *entry = &cooker->entries[cooker->entry_count];
    memcpy(entry->path, relative_path.bytes, relative_path.length_bytes);
    entry->path[relative_path.length_bytes] = ASSET_COOKER_CHAR_NULL;
    entry->path_len = relative_path.length_bytes;
    entry->data = data;
    entry->data_size = data_size;

    cooker->entry_count += ASSET_COOKER_SIZE_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_cooker_pack(
    AssetCooker *cooker,
    Allocator *out_allocator,
    uint8_t **out_blob_bytes,
    size_t *out_blob_size)
{
    if (cooker == NULL || out_allocator == NULL || out_blob_bytes == NULL || out_blob_size == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (cooker->entry_count == ASSET_COOKER_SIZE_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    VfsArchiveBuildEntry build_entries[ASSET_COOKER_MAX_ENTRIES];
    memset(build_entries, (int)ASSET_COOKER_U32_ZERO, sizeof(build_entries));

    for (size_t i = ASSET_COOKER_SIZE_ZERO; i < cooker->entry_count; ++i) {
        build_entries[i].relative_path = string_view_from_parts(cooker->entries[i].path, cooker->entries[i].path_len);
        build_entries[i].content.bytes = cooker->entries[i].data;
        build_entries[i].content.length_bytes = cooker->entries[i].data_size;
        build_entries[i].modified_timestamp_ticks = ASSET_COOKER_U64_ZERO;
    }

    return vfs_archive_pack_to_buffer(
        out_allocator,
        build_entries,
        cooker->entry_count,
        out_blob_bytes,
        out_blob_size);
}

ENGINE_NODISCARD EngineResult asset_cooker_cleanup(
    AssetCooker *cooker)
{
    if (cooker == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(cooker, (int)ASSET_COOKER_U32_ZERO, sizeof(AssetCooker));
    return ENGINE_RESULT_OK;
}
