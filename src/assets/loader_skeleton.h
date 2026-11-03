#ifndef ASSETS_LOADER_SKELETON_H
#define ASSETS_LOADER_SKELETON_H

#include "assets/asset_defs.h"
#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_skeleton_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_skeleton_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

EngineResult loader_skeleton_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_skeleton_can_hot_reload(void);

#endif
