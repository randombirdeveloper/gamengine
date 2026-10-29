#include "assets/asset_loader_table.h"
#include <string.h>

void asset_loader_table_init(AssetLoaderTable *table)
{
    if (table == NULL) {
        return;
    }
    memset(table, ASSET_BYTE_ZERO, sizeof(AssetLoaderTable));
}

ENGINE_NODISCARD EngineResult asset_loader_table_register(
    AssetLoaderTable *table,
    const AssetLoaderVTable *loader)
{
    if (table == NULL || loader == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = ASSET_INDEX_FIRST; i < table->count; i += ASSET_INDEX_STEP) {
        if (table->entries[i].asset_type == loader->asset_type) {
            table->entries[i] = *loader;
            return ENGINE_RESULT_OK;
        }
    }
    if (table->count >= ASSET_MAX_LOADERS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    table->entries[table->count] = *loader;
    table->count += ASSET_COUNT_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult asset_loader_table_find(
    const AssetLoaderTable *table,
    AssetTypeId asset_type,
    const AssetLoaderVTable **out_loader)
{
    if (table == NULL || out_loader == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_loader = NULL;
    for (size_t i = ASSET_INDEX_FIRST; i < table->count; i += ASSET_INDEX_STEP) {
        if (table->entries[i].asset_type == asset_type) {
            *out_loader = &table->entries[i];
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

void asset_loader_table_unload_resource(
    const AssetLoaderTable *table,
    Allocator *allocator,
    AssetTypeId asset_type,
    void *asset_data)
{
    if (table == NULL || allocator == NULL || asset_data == NULL) {
        return;
    }
    const AssetLoaderVTable *loader = NULL;
    if (asset_loader_table_find(table, asset_type, &loader) == ENGINE_RESULT_OK) {
        engine_result_ignore(loader->unload_resource(allocator, asset_data));
    }
}
