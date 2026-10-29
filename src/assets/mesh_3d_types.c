#include "assets/mesh_3d_types.h"
#include <string.h>

ENGINE_NODISCARD EngineResult mesh_3d_init(
    AssetMesh3D *mesh,
    Allocator *allocator,
    uint32_t vertex_count,
    uint32_t index_count)
{
    if (mesh == NULL || allocator == NULL || vertex_count == MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(mesh, (int)MESH_3D_U32_ZERO, sizeof(AssetMesh3D));
    mesh->allocator = allocator;
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;

    size_t v_bytes = (size_t)vertex_count * sizeof(Vertex3D);
    EngineResult res = allocator_alloc(allocator, v_bytes, _Alignof(Vertex3D), (void **)&mesh->vertices);
    if (res != ENGINE_RESULT_OK) return res;
    memset(mesh->vertices, (int)MESH_3D_U32_ZERO, v_bytes);

    if (index_count > MESH_3D_U32_ZERO) {
        size_t idx_bytes = (size_t)index_count * sizeof(uint32_t);
        res = allocator_alloc(allocator, idx_bytes, _Alignof(uint32_t), (void **)&mesh->indices);
        if (res != ENGINE_RESULT_OK) {
            engine_result_ignore(allocator_free(allocator, mesh->vertices, v_bytes));
            mesh->vertices = NULL;
            return res;
        }
        memset(mesh->indices, (int)MESH_3D_U32_ZERO, idx_bytes);
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult mesh_3d_cleanup(AssetMesh3D *mesh)
{
    if (mesh == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (mesh->allocator != NULL) {
        if (mesh->vertices != NULL && mesh->vertex_count > MESH_3D_U32_ZERO) {
            size_t v_bytes = (size_t)mesh->vertex_count * sizeof(Vertex3D);
            engine_result_ignore(allocator_free(mesh->allocator, mesh->vertices, v_bytes));
            mesh->vertices = NULL;
        }
        if (mesh->indices != NULL && mesh->index_count > MESH_3D_U32_ZERO) {
            size_t idx_bytes = (size_t)mesh->index_count * sizeof(uint32_t);
            engine_result_ignore(allocator_free(mesh->allocator, mesh->indices, idx_bytes));
            mesh->indices = NULL;
        }
    }
    mesh->vertex_count = MESH_3D_U32_ZERO;
    mesh->index_count = MESH_3D_U32_ZERO;
    mesh->submesh_count = MESH_3D_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult material_3d_init(AssetMaterial3D *mat)
{
    if (mat == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(mat, (int)MESH_3D_U32_ZERO, sizeof(AssetMaterial3D));
    mat->albedo_factor = vec4_create(MESH_3D_FLOAT_ONE, MESH_3D_FLOAT_ONE, MESH_3D_FLOAT_ONE, MESH_3D_FLOAT_ONE);
    mat->metallic_factor = MESH_3D_FLOAT_ZERO;
    mat->roughness_factor = MESH_3D_FLOAT_ONE;
    mat->emissive_factor = vec3_create(MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ZERO, MESH_3D_FLOAT_ZERO);
    mat->alpha_cutout = false;
    mat->alpha_cutoff = MESH_3D_DEFAULT_CUTOFF;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult cubemap_init(AssetCubemap *cube, uint32_t face_resolution)
{
    if (cube == NULL || face_resolution == MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(cube, (int)MESH_3D_U32_ZERO, sizeof(AssetCubemap));
    cube->face_resolution = face_resolution;
    cube->mip_levels = MESH_3D_U32_ONE;
    return ENGINE_RESULT_OK;
}
