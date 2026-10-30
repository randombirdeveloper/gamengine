#ifndef ASSETS_MESH_OBJ_LOADER_H
#define ASSETS_MESH_OBJ_LOADER_H

#include "assets/mesh_3d_types.h"
#include "assets/mesh_obj_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

ENGINE_NODISCARD EngineResult mesh_obj_load_from_bytes(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    AssetMesh3D **out_mesh);

ENGINE_NODISCARD EngineResult mesh_obj_free(
    Allocator *allocator,
    AssetMesh3D *mesh);

#endif
