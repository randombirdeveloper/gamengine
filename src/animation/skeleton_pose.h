#ifndef ANIMATION_SKELETON_POSE_H
#define ANIMATION_SKELETON_POSE_H

#include <stdbool.h>
#include <stdint.h>
#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"
#include "math/quat.h"
#include "math/vec3.h"
#include "memory/allocator.h"

typedef struct JointTransform {
    Vec3 translation;
    Quat rotation;
    Vec3 scale;
} JointTransform;

typedef struct SkeletonPose {
    Allocator *allocator;
    uint32_t joint_count;
    JointTransform *local_transforms;
    Mat4 *global_matrices;
    Mat4 *palette_matrices;
} SkeletonPose;

ENGINE_NODISCARD EngineResult skeleton_pose_create(
    Allocator *allocator, uint32_t joint_count, SkeletonPose **out_pose);

ENGINE_NODISCARD EngineResult skeleton_pose_destroy(
    SkeletonPose *pose);

ENGINE_NODISCARD EngineResult skeleton_pose_reset_to_bind(
    SkeletonPose *pose, const AssetSkeleton *skeleton);

ENGINE_NODISCARD EngineResult skeleton_pose_evaluate_globals(
    SkeletonPose *pose, const AssetSkeleton *skeleton);

ENGINE_NODISCARD EngineResult skeleton_pose_evaluate_palette(
    SkeletonPose *pose, const AssetSkeleton *skeleton);

ENGINE_NODISCARD EngineResult skeleton_pose_get_socket_transform(
    const SkeletonPose *pose, const AssetSkeleton *skeleton, uint32_t socket_index, Mat4 *out_matrix);

ENGINE_NODISCARD EngineResult skeleton_pose_blend(
    const SkeletonPose *pose_a, const SkeletonPose *pose_b, float weight_b, SkeletonPose *out_pose);

#endif
