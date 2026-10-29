#ifndef ASSETS_LOADER_RAW_BINARY_H
#define ASSETS_LOADER_RAW_BINARY_H

#include "assets/asset_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_raw_binary_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_raw_binary_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

ENGINE_NODISCARD EngineResult loader_raw_binary_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_raw_binary_can_hot_reload(void);

#endif
