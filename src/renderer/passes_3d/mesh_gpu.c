#include "renderer/passes_3d/mesh_gpu.h"
#include <math.h>
#include <string.h>
#include "assets/skeletal_types.h"
#include "core/core_defs.h"

EngineResult mesh_gpu_upload(RhiDevice *device, const AssetMesh3D *source, MeshGpu *out_mesh)
{
    if (device == NULL || source == NULL || out_mesh == NULL || source->vertices == NULL || source->indices == NULL ||
        source->vertex_count == U32_ZERO || source->index_count == U32_ZERO || source->submesh_count > MESH_3D_MAX_SUBMESHES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t index = U32_ZERO; index < source->index_count; index += U32_ONE) {
        if (source->indices[index] >= source->vertex_count) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    for (uint32_t index = U32_ZERO; index < source->vertex_count; index += U32_ONE) {
        Vec3 position = source->vertices[index].position;
        if (!isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    size_t vertex_bytes = SIZE_ZERO;
    size_t index_bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(source->vertex_count, sizeof(Vertex3D), &vertex_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(source->index_count, sizeof(uint32_t), &index_bytes);
    }
    if (status != ENGINE_RESULT_OK || vertex_bytes > UINT32_MAX || index_bytes > UINT32_MAX) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    MeshGpu mesh = {0};
    mesh.vertices = RHI_BUFFER_HANDLE_INVALID;
    mesh.indices = RHI_BUFFER_HANDLE_INVALID;
    RhiBufferDesc vertices = {vertex_bytes, RHI_BUFFER_USAGE_VERTEX};
    RhiBufferDesc indices = {index_bytes, RHI_BUFFER_USAGE_INDEX};
    status = rhi_device_create_buffer(device, &vertices, &mesh.vertices);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_create_buffer(device, &indices, &mesh.indices);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_buffer(device, mesh.vertices, SIZE_ZERO, source->vertices, vertex_bytes);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_buffer(device, mesh.indices, SIZE_ZERO, source->indices, index_bytes);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(mesh_gpu_release(device, &mesh));
        return status;
    }
    mesh.index_count = source->index_count;
    mesh.bounds = source->total_bounds;
    mesh.submesh_count = source->submesh_count;
    memcpy(mesh.submeshes, source->submeshes, (size_t)source->submesh_count * sizeof(Submesh3D));
    *out_mesh = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult skinned_mesh_gpu_upload(RhiDevice *device, const AssetSkinnedMesh *source, MeshGpu *out_mesh)
{
    if (device == NULL || source == NULL || out_mesh == NULL || source->vertices == NULL || source->indices == NULL ||
        source->vertex_count == U32_ZERO || source->index_count == U32_ZERO || source->submesh_count > MESH_3D_MAX_SUBMESHES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t index = U32_ZERO; index < source->index_count; index += U32_ONE) {
        if (source->indices[index] >= source->vertex_count) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    for (uint32_t index = U32_ZERO; index < source->vertex_count; index += U32_ONE) {
        Vec3 position = source->vertices[index].position;
        if (!isfinite(position.x) || !isfinite(position.y) || !isfinite(position.z)) {
            return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
        }
    }
    size_t vertex_bytes = SIZE_ZERO;
    size_t index_bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(source->vertex_count, sizeof(SkinnedVertex), &vertex_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(source->index_count, sizeof(uint32_t), &index_bytes);
    }
    if (status != ENGINE_RESULT_OK || vertex_bytes > UINT32_MAX || index_bytes > UINT32_MAX) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    MeshGpu mesh = {0};
    mesh.vertices = RHI_BUFFER_HANDLE_INVALID;
    mesh.indices = RHI_BUFFER_HANDLE_INVALID;
    RhiBufferDesc vertices = {vertex_bytes, RHI_BUFFER_USAGE_VERTEX};
    RhiBufferDesc indices = {index_bytes, RHI_BUFFER_USAGE_INDEX};
    status = rhi_device_create_buffer(device, &vertices, &mesh.vertices);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_create_buffer(device, &indices, &mesh.indices);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_buffer(device, mesh.vertices, SIZE_ZERO, source->vertices, vertex_bytes);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_device_update_buffer(device, mesh.indices, SIZE_ZERO, source->indices, index_bytes);
    }
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(mesh_gpu_release(device, &mesh));
        return status;
    }
    mesh.index_count = source->index_count;
    mesh.bounds = source->total_bounds;
    mesh.submesh_count = source->submesh_count;
    memcpy(mesh.submeshes, source->submeshes, (size_t)source->submesh_count * sizeof(Submesh3D));
    *out_mesh = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult mesh_gpu_release(RhiDevice *device, MeshGpu *mesh)
{
    if (device == NULL || mesh == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (rhi_buffer_handle_is_valid(mesh->vertices)) {
        engine_result_ignore(rhi_device_destroy_buffer(device, mesh->vertices));
    }
    if (rhi_buffer_handle_is_valid(mesh->indices)) {
        engine_result_ignore(rhi_device_destroy_buffer(device, mesh->indices));
    }
    MeshGpu cleared = {0};
    cleared.vertices = RHI_BUFFER_HANDLE_INVALID;
    cleared.indices = RHI_BUFFER_HANDLE_INVALID;
    *mesh = cleared;
    return ENGINE_RESULT_OK;
}
