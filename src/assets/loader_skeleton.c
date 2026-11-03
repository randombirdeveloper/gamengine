#include "assets/loader_skeleton.h"
#include <math.h>
#include <string.h>
#include "assets/loader_skeleton_defs.h"
#include "core/core_defs.h"

static bool validate_floats(const float *values, size_t count)
{
    for (size_t i = SIZE_ZERO; i < count; i += SIZE_ONE) {
        if (!isfinite(values[i])) { return false; }
    }
    return true;
}

ENGINE_NODISCARD EngineResult loader_skeleton_load(
    Allocator *allocator, const uint8_t *bytes, size_t byte_count, void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_asset_data = NULL;
    if (byte_count < LOADER_SKELETON_MIN_HEADER_SIZE) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (memcmp(bytes + LOADER_SKELETON_HEADER_OFF_MAGIC, SKELETON_MAGIC, SKELETON_MAGIC_LEN) != I32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t version = U32_ZERO;
    uint32_t joint_count = U32_ZERO;
    uint32_t socket_count = U32_ZERO;
    memcpy(&version, bytes + LOADER_SKELETON_HEADER_OFF_VERSION, sizeof(version));
    memcpy(&joint_count, bytes + LOADER_SKELETON_HEADER_OFF_JOINTS, sizeof(joint_count));
    memcpy(&socket_count, bytes + LOADER_SKELETON_HEADER_OFF_SOCKETS, sizeof(socket_count));
    if (version != SKELETON_FORMAT_VERSION || joint_count > SKELETON_MAX_JOINTS || socket_count > SKELETON_MAX_SOCKETS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t joints_bytes = SIZE_ZERO;
    size_t sockets_bytes = SIZE_ZERO;
    EngineResult status = memory_multiply_size_checked(joint_count, LOADER_SKELETON_JOINT_RECORD_SIZE, &joints_bytes);
    if (status == ENGINE_RESULT_OK) {
        status = memory_multiply_size_checked(socket_count, LOADER_SKELETON_SOCKET_RECORD_SIZE, &sockets_bytes);
    }
    if (status != ENGINE_RESULT_OK) { return status; }
    size_t expected_total = LOADER_SKELETON_MIN_HEADER_SIZE + joints_bytes + sockets_bytes;
    if (byte_count < expected_total) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    SkelJoint *joints = NULL;
    if (joint_count > U32_ZERO) {
        size_t alloc_bytes = joint_count * sizeof(SkelJoint);
        status = allocator_alloc_zeroed(allocator, alloc_bytes, _Alignof(SkelJoint), (void **)&joints);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    SkelSocket *sockets = NULL;
    if (socket_count > U32_ZERO) {
        size_t alloc_bytes = socket_count * sizeof(SkelSocket);
        status = allocator_alloc_zeroed(allocator, alloc_bytes, _Alignof(SkelSocket), (void **)&sockets);
        if (status != ENGINE_RESULT_OK) {
            if (joints != NULL) { engine_result_ignore(allocator_free(allocator, joints, joint_count * sizeof(SkelJoint))); }
            return status;
        }
    }
    const uint8_t *cursor = bytes + LOADER_SKELETON_MIN_HEADER_SIZE;
    for (uint32_t i = U32_ZERO; i < joint_count; i += U32_ONE) {
        memcpy(joints[i].name, cursor, SKELETON_MAX_NAME_BYTES);
        joints[i].name[SKELETON_MAX_NAME_BYTES - U32_ONE] = LOADER_SKELETON_CHAR_TERMINATOR;
        cursor += SKELETON_MAX_NAME_BYTES;
        memcpy(&joints[i].parent_index, cursor, sizeof(int32_t));
        cursor += sizeof(int32_t);
        memcpy(&joints[i].inverse_bind_matrix, cursor, sizeof(Mat4));
        cursor += sizeof(Mat4);
        if (joints[i].parent_index >= (int32_t)i) {
            if (sockets != NULL) { engine_result_ignore(allocator_free(allocator, sockets, socket_count * sizeof(SkelSocket))); }
            if (joints != NULL) { engine_result_ignore(allocator_free(allocator, joints, joint_count * sizeof(SkelJoint))); }
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        if (!validate_floats(joints[i].inverse_bind_matrix.m, LOADER_SKELETON_MAT4_FLOATS)) {
            if (sockets != NULL) { engine_result_ignore(allocator_free(allocator, sockets, socket_count * sizeof(SkelSocket))); }
            if (joints != NULL) { engine_result_ignore(allocator_free(allocator, joints, joint_count * sizeof(SkelJoint))); }
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    for (uint32_t i = U32_ZERO; i < socket_count; i += U32_ONE) {
        memcpy(sockets[i].name, cursor, SKELETON_MAX_NAME_BYTES);
        sockets[i].name[SKELETON_MAX_NAME_BYTES - U32_ONE] = LOADER_SKELETON_CHAR_TERMINATOR;
        cursor += SKELETON_MAX_NAME_BYTES;
        memcpy(&sockets[i].joint_index, cursor, sizeof(uint32_t));
        cursor += sizeof(uint32_t);
        memcpy(&sockets[i].relative_transform, cursor, sizeof(Mat4));
        cursor += sizeof(Mat4);
        if (sockets[i].joint_index >= joint_count ||
            !validate_floats(sockets[i].relative_transform.m, LOADER_SKELETON_MAT4_FLOATS)) {
            if (sockets != NULL) { engine_result_ignore(allocator_free(allocator, sockets, socket_count * sizeof(SkelSocket))); }
            if (joints != NULL) { engine_result_ignore(allocator_free(allocator, joints, joint_count * sizeof(SkelJoint))); }
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    AssetSkeleton *skel = NULL;
    status = allocator_alloc_zeroed(allocator, sizeof(AssetSkeleton), _Alignof(AssetSkeleton), (void **)&skel);
    if (status != ENGINE_RESULT_OK) {
        if (sockets != NULL) { engine_result_ignore(allocator_free(allocator, sockets, socket_count * sizeof(SkelSocket))); }
        if (joints != NULL) { engine_result_ignore(allocator_free(allocator, joints, joint_count * sizeof(SkelJoint))); }
        return status;
    }
    skel->allocator = allocator;
    skel->joints = joints;
    skel->joint_count = joint_count;
    skel->sockets = sockets;
    skel->socket_count = socket_count;
    *out_asset_data = skel;
    return ENGINE_RESULT_OK;
}

EngineResult loader_skeleton_unload(Allocator *allocator, void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    AssetSkeleton *skel = (AssetSkeleton *)asset_data;
    if (skel->sockets != NULL && skel->socket_count > U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, skel->sockets, skel->socket_count * sizeof(SkelSocket)));
    }
    if (skel->joints != NULL && skel->joint_count > U32_ZERO) {
        engine_result_ignore(allocator_free(allocator, skel->joints, skel->joint_count * sizeof(SkelJoint)));
    }
    return allocator_free(allocator, skel, sizeof(AssetSkeleton));
}

bool loader_skeleton_can_hot_reload(void)
{
    return false;
}

EngineResult loader_skeleton_create_vtable(AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_vtable = (AssetLoaderVTable){
        .asset_type = ASSET_TYPE_SKELETON,
        .load_from_bytes = loader_skeleton_load,
        .unload_resource = loader_skeleton_unload,
        .can_hot_reload = loader_skeleton_can_hot_reload
    };
    return ENGINE_RESULT_OK;
}
