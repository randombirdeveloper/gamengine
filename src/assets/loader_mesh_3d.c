#include "assets/loader_mesh_3d.h"
#include <string.h>

ENGINE_NODISCARD EngineResult loader_mesh_3d_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_MESH_3D;
    out_vtable->load_from_bytes = loader_mesh_3d_load;
    out_vtable->unload_resource = loader_mesh_3d_unload;
    out_vtable->can_hot_reload = loader_mesh_3d_can_hot_reload;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_mesh_3d_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < sizeof(Mesh3DHeaderDisk)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    const Mesh3DHeaderDisk *hdr = (const Mesh3DHeaderDisk *)bytes;
    if (memcmp(hdr->magic, MESH_3D_MAGIC, MESH_3D_MAGIC_LEN) != (int)MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->version != MESH_3D_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->submesh_count > MESH_3D_MAX_SUBMESHES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    size_t v_size = (size_t)hdr->vertex_count * sizeof(Vertex3D);
    size_t i_size = (size_t)hdr->index_count * sizeof(uint32_t);
    size_t s_size = (size_t)hdr->submesh_count * sizeof(Submesh3D);
    size_t expected_size = sizeof(Mesh3DHeaderDisk) + v_size + i_size + s_size;

    if (byte_count < expected_size) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    AssetMesh3D *mesh = NULL;
    EngineResult res = allocator_alloc(allocator, sizeof(AssetMesh3D), _Alignof(AssetMesh3D), (void **)&mesh);
    if (res != ENGINE_RESULT_OK) return res;

    res = mesh_3d_init(mesh, allocator, hdr->vertex_count, hdr->index_count);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, mesh, sizeof(AssetMesh3D)));
        return res;
    }

    size_t offset = sizeof(Mesh3DHeaderDisk);
    if (v_size > MESH_3D_U32_ZERO) {
        memcpy(mesh->vertices, bytes + offset, v_size);
        offset += v_size;
    }
    if (i_size > MESH_3D_U32_ZERO) {
        memcpy(mesh->indices, bytes + offset, i_size);
        offset += i_size;
    }
    if (s_size > MESH_3D_U32_ZERO) {
        memcpy(mesh->submeshes, bytes + offset, s_size);
    }

    mesh->submesh_count = hdr->submesh_count;
    mesh->total_bounds = hdr->total_bounds;
    *out_asset_data = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult loader_mesh_3d_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetMesh3D *mesh = (AssetMesh3D *)asset_data;
    engine_result_ignore(mesh_3d_cleanup(mesh));
    return allocator_free(allocator, mesh, sizeof(AssetMesh3D));
}

bool loader_mesh_3d_can_hot_reload(void)
{
    return true;
}
