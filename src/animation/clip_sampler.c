#include "animation/clip_sampler.h"
#include <math.h>
#include "animation/animation_defs.h"
#include "animation/clip_sampler_defs.h"
#include "core/core_defs.h"

EngineResult clip_sampler_sample_track(
    const SkeletalJointTrack *track, float time_seconds, JointTransform *out_transform)
{
    if (track == NULL || out_transform == NULL || track->keyframes == NULL || track->keyframe_count == COUNT_ZERO ||
        !isfinite(time_seconds)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (track->keyframe_count == COUNT_ONE) {
        out_transform->translation = track->keyframes[INDEX_FIRST].position;
        out_transform->rotation = track->keyframes[INDEX_FIRST].rotation;
        out_transform->scale = track->keyframes[INDEX_FIRST].scale;
        return ENGINE_RESULT_OK;
    }
    if (time_seconds <= track->keyframes[INDEX_FIRST].time_seconds) {
        out_transform->translation = track->keyframes[INDEX_FIRST].position;
        out_transform->rotation = track->keyframes[INDEX_FIRST].rotation;
        out_transform->scale = track->keyframes[INDEX_FIRST].scale;
        return ENGINE_RESULT_OK;
    }
    uint32_t last_idx = track->keyframe_count - U32_ONE;
    if (time_seconds >= track->keyframes[last_idx].time_seconds) {
        out_transform->translation = track->keyframes[last_idx].position;
        out_transform->rotation = track->keyframes[last_idx].rotation;
        out_transform->scale = track->keyframes[last_idx].scale;
        return ENGINE_RESULT_OK;
    }
    for (uint32_t k = U32_ZERO; k < last_idx; k += U32_ONE) {
        float t0 = track->keyframes[k].time_seconds;
        float t1 = track->keyframes[k + U32_ONE].time_seconds;
        if (time_seconds >= t0 && time_seconds <= t1) {
            float dt = t1 - t0;
            float alpha = (dt > CLIP_SAMPLER_TIME_EPSILON) ? ((time_seconds - t0) / dt) : ANIMATION_TIME_ZERO;
            alpha = fminf(fmaxf(alpha, ANIMATION_WEIGHT_MIN), ANIMATION_WEIGHT_MAX);
            out_transform->translation = vec3_lerp(
                track->keyframes[k].position,
                track->keyframes[k + U32_ONE].position, alpha);
            out_transform->rotation = quat_slerp(
                track->keyframes[k].rotation,
                track->keyframes[k + U32_ONE].rotation, alpha);
            out_transform->scale = vec3_lerp(
                track->keyframes[k].scale,
                track->keyframes[k + U32_ONE].scale, alpha);
            return ENGINE_RESULT_OK;
        }
    }
    out_transform->translation = track->keyframes[last_idx].position;
    out_transform->rotation = track->keyframes[last_idx].rotation;
    out_transform->scale = track->keyframes[last_idx].scale;
    return ENGINE_RESULT_OK;
}

EngineResult clip_sampler_sample_clip(
    const AssetSkeletalClip *clip, float time_seconds, SkeletonPose *out_pose)
{
    if (clip == NULL || out_pose == NULL || !isfinite(time_seconds) || clip->duration_seconds <= ANIMATION_TIME_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float t = fminf(fmaxf(time_seconds, ANIMATION_TIME_ZERO), clip->duration_seconds);
    for (uint32_t i = U32_ZERO; i < clip->track_count; i += U32_ONE) {
        uint32_t j_idx = clip->tracks[i].joint_index;
        if (j_idx < out_pose->joint_count) {
            EngineResult res = clip_sampler_sample_track(&clip->tracks[i], t, &out_pose->local_transforms[j_idx]);
            if (res != ENGINE_RESULT_OK) { return res; }
        }
    }
    return ENGINE_RESULT_OK;
}
