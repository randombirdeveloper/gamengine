#include "assets/loader_mesh_3d.h"
#include <string.h>
#include <math.h>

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
    *out_asset_data = NULL;
    if (byte_count < sizeof(Mesh3DHeaderDisk)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }

    Mesh3DHeaderDisk header = {0};
    memcpy(&header, bytes, sizeof(header));
    const Mesh3DHeaderDisk *hdr = &header;
    if (memcmp(hdr->magic, MESH_3D_MAGIC, MESH_3D_MAGIC_LEN) != (int)MESH_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->version != MESH_3D_FORMAT_VERSION) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (hdr->submesh_count > MESH_3D_MAX_SUBMESHES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }

    size_t remaining = byte_count - sizeof(Mesh3DHeaderDisk);
    if ((size_t)hdr->vertex_count > remaining / sizeof(Vertex3D)) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    size_t v_size = (size_t)hdr->vertex_count * sizeof(Vertex3D);
    remaining -= v_size;
    if ((size_t)hdr->index_count > remaining / sizeof(uint32_t)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    size_t i_size = (size_t)hdr->index_count * sizeof(uint32_t);
    remaining -= i_size;
    if ((size_t)hdr->submesh_count > remaining / sizeof(Submesh3D)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    size_t s_size = (size_t)hdr->submesh_count * sizeof(Submesh3D);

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
    for (uint32_t index = MESH_3D_U32_ZERO; index < mesh->index_count; index += MESH_3D_U32_ONE) {
        if (mesh->indices[index] >= mesh->vertex_count) {
            engine_result_ignore(loader_mesh_3d_unload(allocator, mesh));
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    for (uint32_t index = MESH_3D_U32_ZERO; index < mesh->vertex_count; index += MESH_3D_U32_ONE) {
        Vec3 position = mesh->vertices[index].position;
        if (!isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
            engine_result_ignore(loader_mesh_3d_unload(allocator, mesh));
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    for (uint32_t index = MESH_3D_U32_ZERO; index < mesh->submesh_count; index += MESH_3D_U32_ONE) {
        Submesh3D submesh = mesh->submeshes[index];
        if (submesh.first_index > mesh->index_count || submesh.index_count > mesh->index_count - submesh.first_index) {
            engine_result_ignore(loader_mesh_3d_unload(allocator, mesh));
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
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
