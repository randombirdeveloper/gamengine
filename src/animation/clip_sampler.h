#ifndef ANIMATION_CLIP_SAMPLER_H
#define ANIMATION_CLIP_SAMPLER_H

#include <stdbool.h>
#include <stdint.h>
#include "animation/skeleton_pose.h"
#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"

ENGINE_NODISCARD EngineResult clip_sampler_sample_track(
    const SkeletalJointTrack *track, float time_seconds, JointTransform *out_transform);

ENGINE_NODISCARD EngineResult clip_sampler_sample_clip(
    const AssetSkeletalClip *clip, float time_seconds, SkeletonPose *out_pose);

#endif
