#ifndef ASSETS_LOADER_TILEMAP_H
#define ASSETS_LOADER_TILEMAP_H

#include "assets/loader_tilemap_defs.h"
#include "core/compiler_attributes.h"

ENGINE_NODISCARD EngineResult loader_tilemap_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_tilemap_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

EngineResult loader_tilemap_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_tilemap_can_hot_reload(void);

ENGINE_NODISCARD EngineResult loader_tilemap_get_tile(
    const AssetTilemap *map,
    uint32_t layer,
    uint32_t x,
    uint32_t y,
    uint32_t *out_tile_id);

#endif
