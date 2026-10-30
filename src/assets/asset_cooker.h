#ifndef ASSETS_ASSET_COOKER_H
#define ASSETS_ASSET_COOKER_H

#include "assets/asset_cooker_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "vfs/vfs_archive_format.h"

typedef struct AssetCookerEntry {
    char path[ASSET_COOKER_MAX_PATH_BYTES];
    size_t path_len;
    const uint8_t *data;
    size_t data_size;
} AssetCookerEntry;

typedef struct AssetCooker {
    Allocator *allocator;
    AssetCookerEntry entries[ASSET_COOKER_MAX_ENTRIES];
    size_t entry_count;
} AssetCooker;

ENGINE_NODISCARD EngineResult asset_cooker_init(
    AssetCooker *cooker,
    Allocator *allocator);

ENGINE_NODISCARD EngineResult asset_cooker_add_entry(
    AssetCooker *cooker,
    StringView relative_path,
    const uint8_t *data,
    size_t data_size);

ENGINE_NODISCARD EngineResult asset_cooker_pack(
    AssetCooker *cooker,
    Allocator *out_allocator,
    uint8_t **out_blob_bytes,
    size_t *out_blob_size);

ENGINE_NODISCARD EngineResult asset_cooker_cleanup(
    AssetCooker *cooker);

#endif
