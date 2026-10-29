#ifndef ASSETS_LOADER_SPRITE_ATLAS_H
#define ASSETS_LOADER_SPRITE_ATLAS_H

#include "assets/loader_sprite_atlas_defs.h"
#include "core/compiler_attributes.h"
#include "core/string_view.h"

ENGINE_NODISCARD EngineResult loader_sprite_atlas_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_sprite_atlas_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

EngineResult loader_sprite_atlas_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_sprite_atlas_can_hot_reload(void);

ENGINE_NODISCARD EngineResult loader_sprite_atlas_find_region(
    const AssetSpriteAtlas *atlas,
    StringView name,
    const SpriteAtlasRegion **out_region);

ENGINE_NODISCARD EngineResult loader_sprite_atlas_find_region_by_hash(
    const AssetSpriteAtlas *atlas,
    uint64_t name_hash,
    const SpriteAtlasRegion **out_region);

#endif
