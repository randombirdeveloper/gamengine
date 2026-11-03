#include "assets/loader_skinned_mesh.h"
#include <math.h>
#include <string.h>
#include "assets/loader_skinned_mesh_defs.h"
#include "core/core_defs.h"

static bool validate_floats(const float *values, size_t count)
{
    for (size_t i = SIZE_ZERO; i < count; i += SIZE_ONE) {
        if (!isfinite(values[i])) { return false; }
    }
    return true;
}

ENGINE_NODISCARD EngineResult loader_skinned_mesh_load(
    Allocator *allocator, const uint8_t *bytes, size_t byte_count, void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_asset_data = NULL;
    if (byte_count < LOADER_SKINNED_MESH_HEADER_SIZE) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (memcmp(bytes + LOADER_SKINNED_MESH_HEADER_OFF_MAGIC, SKINNED_MESH_MAGIC, SKINNED_MESH_MAGIC_LEN) != I32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t version = U32_ZERO;
    uint32_t vertex_count = U32_ZERO;
    uint32_t index_count = U32_ZERO;
    uint32_t submesh_count = U32_ZERO;
    memcpy(&version, bytes + LOADER_SKINNED_MESH_HEADER_OFF_VERSION, sizeof(version));
    memcpy(&vertex_count, bytes + LOADER_SKINNED_MESH_HEADER_OFF_VERTICES, sizeof(vertex_count));
    memcpy(&index_count, bytes + LOADER_SKINNED_MESH_HEADER_OFF_INDICES, sizeof(index_count));
    memcpy(&submesh_count, bytes + LOADER_SKINNED_MESH_HEADER_OFF_SUBMESHES, sizeof(submesh_count));
    if (version != SKINNED_MESH_FORMAT_VERSION || vertex_count == U32_ZERO ||
        index_count == U32_ZERO || submesh_count == U32_ZERO || submesh_count > SKINNED_MESH_MAX_SUBMESHES) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AABB3 total_bounds = {0};
    memcpy(&total_bounds, bytes + LOADER_SKINNED_MESH_HEADER_OFF_BOUNDS, sizeof(AABB3));
    if (!validate_floats((const float *)&total_bounds, LOADER_SKINNED_MESH_AABB_FLOATS)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t vert_bytes = SIZE_ZERO;
    size_t idx_bytes = SIZE_ZERO;
    size_t sub_bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(vertex_count, LOADER_SKINNED_MESH_VERTEX_DISK_SIZE, &vert_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(index_count, sizeof(uint32_t), &idx_bytes);
    }
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(submesh_count, LOADER_SKINNED_MESH_SUBMESH_DISK_SIZE, &sub_bytes);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t expected_total = LOADER_SKINNED_MESH_HEADER_SIZE + vert_bytes + idx_bytes + sub_bytes;
    if (byte_count < expected_total) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SkinnedVertex *vertices = NULL;
    uint32_t *indices = NULL;
    status = allocator_alloc_zeroed(allocator, vertex_count * sizeof(SkinnedVertex), _Alignof(SkinnedVertex), (void **)&vertices);
    if (status == ENGINE_RESULT_OK) {
        status = allocator_alloc_zeroed(allocator, index_count * sizeof(uint32_t), _Alignof(uint32_t), (void **)&indices);
    }
    if (status != ENGINE_RESULT_OK) {
        if (vertices != NULL) { engine_result_ignore(allocator_free(allocator, vertices, vertex_count * sizeof(SkinnedVertex))); }
        return status;
    }
    const uint8_t *cursor = bytes + LOADER_SKINNED_MESH_HEADER_SIZE;
    for (uint32_t i = U32_ZERO; i < vertex_count; i += U32_ONE) {
        memcpy(&vertices[i].position, cursor, sizeof(Vec3));
        cursor += sizeof(Vec3);
        memcpy(&vertices[i].normal, cursor, sizeof(Vec3));
        cursor += sizeof(Vec3);
        memcpy(&vertices[i].uv, cursor, sizeof(Vec2));
        cursor += sizeof(Vec2);
        memcpy(vertices[i].joint_indices, cursor, SKINNED_MESH_MAX_INFLUENCES);
        cursor += SKINNED_MESH_MAX_INFLUENCES;
        memcpy(vertices[i].joint_weights, cursor, sizeof(float) * SKINNED_MESH_MAX_INFLUENCES);
        cursor += sizeof(float) * SKINNED_MESH_MAX_INFLUENCES;
        float sum = vertices[i].joint_weights[LOADER_SKINNED_MESH_INFLUENCE_0] +
            vertices[i].joint_weights[LOADER_SKINNED_MESH_INFLUENCE_1] +
            vertices[i].joint_weights[LOADER_SKINNED_MESH_INFLUENCE_2] +
            vertices[i].joint_weights[LOADER_SKINNED_MESH_INFLUENCE_3];
        if (fabsf(sum - LOADER_SKINNED_MESH_WEIGHT_TARGET) > LOADER_SKINNED_MESH_WEIGHT_SUM_TOLERANCE ||
            !validate_floats((const float *)&vertices[i].position, LOADER_SKINNED_MESH_VEC3_FLOATS) ||
            !validate_floats((const float *)&vertices[i].normal, LOADER_SKINNED_MESH_VEC3_FLOATS) ||
            !validate_floats((const float *)&vertices[i].uv, LOADER_SKINNED_MESH_VEC2_FLOATS) ||
            !validate_floats(vertices[i].joint_weights, SKINNED_MESH_MAX_INFLUENCES)) {
            engine_result_ignore(allocator_free(allocator, indices, index_count * sizeof(uint32_t)));
            engine_result_ignore(allocator_free(allocator, vertices, vertex_count * sizeof(SkinnedVertex)));
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    for (uint32_t i = U32_ZERO; i < index_count; i += U32_ONE) {
        memcpy(&indices[i], cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        if (indices[i] >= vertex_count) {
            engine_result_ignore(allocator_free(allocator, indices, index_count * sizeof(uint32_t)));
            engine_result_ignore(allocator_free(allocator, vertices, vertex_count * sizeof(SkinnedVertex)));
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    AssetSkinnedMesh *mesh = NULL;
    status = allocator_alloc_zeroed(allocator, sizeof(AssetSkinnedMesh), _Alignof(AssetSkinnedMesh), (void **)&mesh);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, indices, index_count * sizeof(uint32_t)));
        engine_result_ignore(allocator_free(allocator, vertices, vertex_count * sizeof(SkinnedVertex)));
        return status;
    }
    mesh->allocator = allocator;
    mesh->vertices = vertices;
    mesh->indices = indices;
    mesh->vertex_count = vertex_count;
    mesh->index_count = index_count;
    mesh->submesh_count = submesh_count;
    mesh->total_bounds = total_bounds;
    mesh->vertex_buffer = RHI_BUFFER_HANDLE_INVALID;
    mesh->index_buffer = RHI_BUFFER_HANDLE_INVALID;
    for (uint32_t i = U32_ZERO; i < submesh_count; i += U32_ONE) {
        memcpy(&mesh->submeshes[i].first_index, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&mesh->submeshes[i].index_count, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&mesh->submeshes[i].material_slot, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&mesh->submeshes[i].local_bounds, cursor, sizeof(AABB3));
        cursor += sizeof(AABB3);
        if (mesh->submeshes[i].first_index + mesh->submeshes[i].index_count > index_count ||
            !validate_floats((const float *)&mesh->submeshes[i].local_bounds, LOADER_SKINNED_MESH_AABB_FLOATS)) {
            engine_result_ignore(allocator_free(allocator, mesh, sizeof(AssetSkinnedMesh)));
            engine_result_ignore(allocator_free(allocator, indices, index_count * sizeof(uint32_t)));
            engine_result_ignore(allocator_free(allocator, vertices, vertex_count * sizeof(SkinnedVertex)));
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    *out_asset_data = mesh;
    return ENGINE_RESULT_OK;
}

EngineResult loader_skinned_mesh_unload(Allocator *allocator, void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    AssetSkinnedMesh *mesh = (AssetSkinnedMesh *)asset_data;
    if (mesh->indices != NULL && mesh->index_count > U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, mesh->indices, mesh->index_count * sizeof(uint32_t)));
    }
    if (mesh->vertices != NULL && mesh->vertex_count > U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, mesh->vertices, mesh->vertex_count * sizeof(SkinnedVertex)));
    }
    return allocator_free(allocator, mesh, sizeof(AssetSkinnedMesh));
}

bool loader_skinned_mesh_can_hot_reload(void)
{
    return false;
}

EngineResult loader_skinned_mesh_create_vtable(AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_vtable = (AssetLoaderVTable){
        .asset_type = ASSET_TYPE_SKINNED_MESH,
        .load_from_bytes = loader_skinned_mesh_load,
        .unload_resource = loader_skinned_mesh_unload,
        .can_hot_reload = loader_skinned_mesh_can_hot_reload
    };
    return ENGINE_RESULT_OK;
}
