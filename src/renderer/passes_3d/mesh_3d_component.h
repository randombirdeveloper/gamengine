#ifndef RENDERER_PASSES_3D_MESH_3D_COMPONENT_H
#define RENDERER_PASSES_3D_MESH_3D_COMPONENT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/transform3d.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "scene/scene_defs.h"

typedef struct StaticMesh3DComponent {
    uint32_t mesh_asset_id;
    uint32_t material_asset_ids[MESH_3D_MAX_MATERIAL_OVERRIDES];
    uint32_t material_count;
    bool cast_shadows;
    bool receive_shadows;
    bool visible;
    AABB3 cached_world_bounds;
} StaticMesh3DComponent;

typedef struct SkyboxComponent {
    uint32_t cubemap_asset_id;
    Vec4 tint_color;
    float exposure;
    bool enabled;
} SkyboxComponent;

ENGINE_NODISCARD EngineResult mesh_3d_component_init(
    StaticMesh3DComponent *comp);

ENGINE_NODISCARD EngineResult mesh_3d_component_set_mesh(
    StaticMesh3DComponent *comp,
    uint32_t mesh_asset_id);

ENGINE_NODISCARD EngineResult mesh_3d_component_set_material(
    StaticMesh3DComponent *comp,
    uint32_t slot,
    uint32_t material_asset_id);

ENGINE_NODISCARD EngineResult mesh_3d_component_update_bounds(
    StaticMesh3DComponent *comp,
    const Transform3D *transform,
    const AABB3 *local_bounds);

const ComponentReflectionDesc *mesh_3d_component_get_reflection_desc(void);

ENGINE_NODISCARD EngineResult skybox_component_init(
    SkyboxComponent *comp);

const ComponentReflectionDesc *skybox_component_get_reflection_desc(void);

#endif
