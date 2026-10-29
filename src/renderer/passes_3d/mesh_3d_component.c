#include "renderer/passes_3d/mesh_3d_component.h"
#include <string.h>

static const PropertyFieldDesc STATIC_MESH_3D_FIELDS[] = {
    { FIELD_NAME_MESH_ASSET_ID, PROPERTY_FIELD_UINT32, offsetof(StaticMesh3DComponent, mesh_asset_id), sizeof(uint32_t) },
    { FIELD_NAME_CAST_SHADOWS, PROPERTY_FIELD_BOOL, offsetof(StaticMesh3DComponent, cast_shadows), sizeof(bool) },
    { FIELD_NAME_RECEIVE_SHADOWS, PROPERTY_FIELD_BOOL, offsetof(StaticMesh3DComponent, receive_shadows), sizeof(bool) },
    { FIELD_NAME_VISIBLE, PROPERTY_FIELD_BOOL, offsetof(StaticMesh3DComponent, visible), sizeof(bool) }
};

static const ComponentReflectionDesc STATIC_MESH_3D_DESC = {
    COMPONENT_NAME_STATIC_MESH_3D,
    PASSES_3D_SCHEMA_VERSION_ONE,
    sizeof(StaticMesh3DComponent),
    _Alignof(StaticMesh3DComponent),
    STATIC_MESH_3D_FIELDS,
    sizeof(STATIC_MESH_3D_FIELDS) / sizeof(STATIC_MESH_3D_FIELDS[PASSES_3D_INDEX_ZERO])
};

static const PropertyFieldDesc SKYBOX_FIELDS[] = {
    { FIELD_NAME_CUBEMAP_ASSET_ID, PROPERTY_FIELD_UINT32, offsetof(SkyboxComponent, cubemap_asset_id), sizeof(uint32_t) },
    { FIELD_NAME_TINT_COLOR, PROPERTY_FIELD_VEC4, offsetof(SkyboxComponent, tint_color), sizeof(Vec4) },
    { FIELD_NAME_EXPOSURE, PROPERTY_FIELD_FLOAT32, offsetof(SkyboxComponent, exposure), sizeof(float) },
    { FIELD_NAME_ENABLED, PROPERTY_FIELD_BOOL, offsetof(SkyboxComponent, enabled), sizeof(bool) }
};

static const ComponentReflectionDesc SKYBOX_DESC = {
    COMPONENT_NAME_SKYBOX,
    PASSES_3D_SCHEMA_VERSION_ONE,
    sizeof(SkyboxComponent),
    _Alignof(SkyboxComponent),
    SKYBOX_FIELDS,
    sizeof(SKYBOX_FIELDS) / sizeof(SKYBOX_FIELDS[PASSES_3D_INDEX_ZERO])
};

ENGINE_NODISCARD EngineResult mesh_3d_component_init(
    StaticMesh3DComponent *comp)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PASSES_3D_U32_ZERO, sizeof(StaticMesh3DComponent));
    comp->cast_shadows = true;
    comp->receive_shadows = true;
    comp->visible = true;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult mesh_3d_component_set_mesh(
    StaticMesh3DComponent *comp,
    uint32_t mesh_asset_id)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->mesh_asset_id = mesh_asset_id;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult mesh_3d_component_set_material(
    StaticMesh3DComponent *comp,
    uint32_t slot,
    uint32_t material_asset_id)
{
    if (comp == NULL || slot >= MESH_3D_MAX_MATERIAL_OVERRIDES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->material_asset_ids[slot] = material_asset_id;
    if (slot + PASSES_3D_U32_ONE > comp->material_count) {
        comp->material_count = slot + PASSES_3D_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult mesh_3d_component_update_bounds(
    StaticMesh3DComponent *comp,
    const Transform3D *transform,
    const AABB3 *local_bounds)
{
    if (comp == NULL || transform == NULL || local_bounds == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Mat4 world_mat = transform3d_to_mat4(transform);
    comp->cached_world_bounds = aabb3_transform(*local_bounds, world_mat);
    return ENGINE_RESULT_OK;
}

const ComponentReflectionDesc *mesh_3d_component_get_reflection_desc(void)
{
    return &STATIC_MESH_3D_DESC;
}

ENGINE_NODISCARD EngineResult skybox_component_init(
    SkyboxComponent *comp)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PASSES_3D_U32_ZERO, sizeof(SkyboxComponent));
    comp->tint_color = vec4_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    comp->exposure = PASSES_3D_DEFAULT_EXPOSURE;
    comp->enabled = true;
    return ENGINE_RESULT_OK;
}

const ComponentReflectionDesc *skybox_component_get_reflection_desc(void)
{
    return &SKYBOX_DESC;
}
