#ifndef ASSETS_LOADER_MATERIAL_3D_H
#define ASSETS_LOADER_MATERIAL_3D_H

#include "assets/asset_defs.h"
#include "assets/mesh_3d_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult loader_material_3d_create_vtable(
    AssetLoaderVTable *out_vtable);

ENGINE_NODISCARD EngineResult loader_material_3d_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data);

EngineResult loader_material_3d_unload(
    Allocator *allocator,
    void *asset_data);

bool loader_material_3d_can_hot_reload(void);

#endif
