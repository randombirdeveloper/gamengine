#ifndef ASSETS_LOADER_TEXTURE_H
#define ASSETS_LOADER_TEXTURE_H

#include "assets/asset_defs.h"
#include "assets/loader_texture_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_texture_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_texture_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

ENGINE_NODISCARD EngineResult loader_texture_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_texture_can_hot_reload(void);

#endif
