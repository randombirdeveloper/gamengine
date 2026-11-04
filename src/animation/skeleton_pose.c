#include "animation/skeleton_pose.h"
#include <math.h>
#include <string.h>
#include "animation/animation_defs.h"
#include "animation/skeleton_pose_defs.h"
#include "core/core_defs.h"
#include "math/transform3d.h"

ENGINE_NODISCARD EngineResult skeleton_pose_create(
    Allocator *allocator, uint32_t joint_count, SkeletonPose **out_pose)
{
    if (allocator == NULL || out_pose == NULL || joint_count == COUNT_ZERO || joint_count > SKELETON_POSE_MAX_JOINTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_pose = NULL;
    SkeletonPose *pose = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(SkeletonPose), _Alignof(SkeletonPose), (void **)&pose);
    if (res != ENGINE_RESULT_OK) { return res; }

    JointTransform *transforms = NULL;
    Mat4 *globals = NULL;
    Mat4 *palette = NULL;
    res = allocator_alloc_zeroed(allocator, joint_count * sizeof(JointTransform), _Alignof(JointTransform), (void **)&transforms);
    if (res == ENGINE_RESULT_OK) {
        res = allocator_alloc_zeroed(allocator, joint_count * sizeof(Mat4), _Alignof(Mat4), (void **)&globals);
    }
    if (res == ENGINE_RESULT_OK) {
        res = allocator_alloc_zeroed(allocator, joint_count * sizeof(Mat4), _Alignof(Mat4), (void **)&palette);
    }
    if (res != ENGINE_RESULT_OK) {
        if (globals != NULL) { engine_result_ignore(allocator_free(allocator, globals, joint_count * sizeof(Mat4))); }
        if (transforms != NULL) { engine_result_ignore(allocator_free(allocator, transforms, joint_count * sizeof(JointTransform))); }
        engine_result_ignore(allocator_free(allocator, pose, sizeof(SkeletonPose)));
        return res;
    }
    for (uint32_t i = U32_ZERO; i < joint_count; i += U32_ONE) {
        transforms[i].translation = vec3_zero();
        transforms[i].rotation = quat_identity();
        transforms[i].scale = vec3_one();
        globals[i] = mat4_identity();
        palette[i] = mat4_identity();
    }
    pose->allocator = allocator;
    pose->joint_count = joint_count;
    pose->local_transforms = transforms;
    pose->global_matrices = globals;
    pose->palette_matrices = palette;
    *out_pose = pose;
    return ENGINE_RESULT_OK;
}

EngineResult skeleton_pose_destroy(SkeletonPose *pose)
{
    if (pose == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *alloc = pose->allocator;
    uint32_t jc = pose->joint_count;
    if (alloc != NULL) {
        if (pose->palette_matrices != NULL) {
            engine_result_ignore(allocator_free(alloc, pose->palette_matrices, jc * sizeof(Mat4)));
        }
        if (pose->global_matrices != NULL) {
            engine_result_ignore(allocator_free(alloc, pose->global_matrices, jc * sizeof(Mat4)));
        }
        if (pose->local_transforms != NULL) {
            engine_result_ignore(allocator_free(alloc, pose->local_transforms, jc * sizeof(JointTransform)));
        }
        return allocator_free(alloc, pose, sizeof(SkeletonPose));
    }
    return ENGINE_RESULT_OK;
}

EngineResult skeleton_pose_reset_to_bind(SkeletonPose *pose, const AssetSkeleton *skeleton)
{
    if (pose == NULL || skeleton == NULL || skeleton->joints == NULL || pose->joint_count != skeleton->joint_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = U32_ZERO; i < pose->joint_count; i += U32_ONE) {
        const SkelJoint *joint = &skeleton->joints[i];
        Mat4 global_bind = {0};
        if (!mat4_inverse(joint->inverse_bind_matrix, &global_bind)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        Mat4 local_bind = global_bind;
        if (joint->parent_index != SKELETON_NO_PARENT) {
            if (joint->parent_index < I32_ZERO || joint->parent_index >= (int32_t)i) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
            local_bind = mat4_mul(skeleton->joints[joint->parent_index].inverse_bind_matrix, global_bind);
        }
        Transform3D transform = {0};
        if (!transform3d_from_mat4(local_bind, &transform)) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        pose->local_transforms[i] = (JointTransform){transform.position, transform.rotation, transform.scale};
    }
    EngineResult res = skeleton_pose_evaluate_globals(pose, skeleton);
    if (res != ENGINE_RESULT_OK) { return res; }
    return skeleton_pose_evaluate_palette(pose, skeleton);
}

EngineResult skeleton_pose_evaluate_globals(SkeletonPose *pose, const AssetSkeleton *skeleton)
{
    if (pose == NULL || skeleton == NULL || pose->joint_count != skeleton->joint_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = U32_ZERO; i < pose->joint_count; i += U32_ONE) {
        Mat4 local_m = mat4_from_trs(
            pose->local_transforms[i].translation,
            pose->local_transforms[i].rotation,
            pose->local_transforms[i].scale);
        int32_t parent = skeleton->joints[i].parent_index;
        if (parent == SKELETON_NO_PARENT) {
            pose->global_matrices[i] = local_m;
        } else if (parent >= I32_ZERO && parent < (int32_t)i) {
            pose->global_matrices[i] = mat4_mul(pose->global_matrices[parent], local_m);
        } else {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult skeleton_pose_evaluate_palette(SkeletonPose *pose, const AssetSkeleton *skeleton)
{
    if (pose == NULL || skeleton == NULL || pose->joint_count != skeleton->joint_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = U32_ZERO; i < pose->joint_count; i += U32_ONE) {
        pose->palette_matrices[i] = mat4_mul(
            pose->global_matrices[i],
            skeleton->joints[i].inverse_bind_matrix);
    }
    return ENGINE_RESULT_OK;
}

EngineResult skeleton_pose_get_socket_transform(
    const SkeletonPose *pose, const AssetSkeleton *skeleton, uint32_t socket_index, Mat4 *out_matrix)
{
    if (pose == NULL || skeleton == NULL || out_matrix == NULL || socket_index >= skeleton->socket_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t j_idx = skeleton->sockets[socket_index].joint_index;
    if (j_idx >= pose->joint_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_matrix = mat4_mul(
        pose->global_matrices[j_idx],
        skeleton->sockets[socket_index].relative_transform);
    return ENGINE_RESULT_OK;
}

EngineResult skeleton_pose_blend(
    const SkeletonPose *pose_a, const SkeletonPose *pose_b, float weight_b, SkeletonPose *out_pose)
{
    if (pose_a == NULL || pose_b == NULL || out_pose == NULL ||
        pose_a->joint_count != pose_b->joint_count ||
        pose_a->joint_count != out_pose->joint_count ||
        !isfinite(weight_b)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float w = fminf(fmaxf(weight_b, ANIMATION_WEIGHT_MIN), ANIMATION_WEIGHT_MAX);
    for (uint32_t i = U32_ZERO; i < pose_a->joint_count; i += U32_ONE) {
        out_pose->local_transforms[i].translation = vec3_lerp(
            pose_a->local_transforms[i].translation,
            pose_b->local_transforms[i].translation, w);
        out_pose->local_transforms[i].rotation = quat_slerp(
            pose_a->local_transforms[i].rotation,
            pose_b->local_transforms[i].rotation, w);
        out_pose->local_transforms[i].scale = vec3_lerp(
            pose_a->local_transforms[i].scale,
            pose_b->local_transforms[i].scale, w);
    }
    return ENGINE_RESULT_OK;
}
