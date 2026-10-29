#ifndef ASSETS_ASSET_LOADER_TABLE_H
#define ASSETS_ASSET_LOADER_TABLE_H

#include "assets/asset_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct AssetLoaderTable {
    AssetLoaderVTable entries[ASSET_MAX_LOADERS];
    size_t count;
} AssetLoaderTable;

void asset_loader_table_init(
    AssetLoaderTable *table);

ENGINE_NODISCARD EngineResult asset_loader_table_register(
    AssetLoaderTable *table,
    const AssetLoaderVTable *loader);

ENGINE_NODISCARD EngineResult asset_loader_table_find(
    const AssetLoaderTable *table,
    AssetTypeId asset_type,
    const AssetLoaderVTable **out_loader);

void asset_loader_table_unload_resource(
    const AssetLoaderTable *table,
    Allocator *allocator,
    AssetTypeId asset_type,
    void *asset_data);

#endif
