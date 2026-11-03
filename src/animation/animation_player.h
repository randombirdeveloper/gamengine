#ifndef ANIMATION_ANIMATION_PLAYER_H
#define ANIMATION_ANIMATION_PLAYER_H

#include <stdbool.h>
#include <stdint.h>
#include "animation/clip_events.h"
#include "animation/skeleton_pose.h"
#include "assets/skeletal_types.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/mat4.h"
#include "memory/allocator.h"

typedef struct AnimationPlayer {
    Allocator *allocator;
    const AssetSkeleton *skeleton;
    const AssetSkeletalClip *current_clip;
    const AssetSkeletalClip *blend_clip;
    float current_time;
    float blend_time;
    float blend_duration;
    float blend_weight;
    float playback_speed;
    bool looping;
    bool blend_looping;
    bool is_blending;
    SkeletonPose *pose_current;
    SkeletonPose *pose_blend;
    SkeletonPose *pose_final;
} AnimationPlayer;

ENGINE_NODISCARD EngineResult animation_player_create(
    Allocator *allocator, const AssetSkeleton *skeleton, AnimationPlayer **out_player);

ENGINE_NODISCARD EngineResult animation_player_destroy(
    AnimationPlayer *player);

ENGINE_NODISCARD EngineResult animation_player_play(
    AnimationPlayer *player, const AssetSkeletalClip *clip, bool loop);

ENGINE_NODISCARD EngineResult animation_player_crossfade(
    AnimationPlayer *player, const AssetSkeletalClip *next_clip, float blend_duration, bool loop);

ENGINE_NODISCARD EngineResult animation_player_update_fixed_step(
    AnimationPlayer *player, float delta_time, ClipEventBuffer *out_events);

ENGINE_NODISCARD EngineResult animation_player_seek(
    AnimationPlayer *player, float target_time);

ENGINE_NODISCARD const SkeletonPose *animation_player_get_pose(
    const AnimationPlayer *player);

ENGINE_NODISCARD EngineResult animation_player_get_palette(
    const AnimationPlayer *player, const Mat4 **out_matrices, uint32_t *out_count);

ENGINE_NODISCARD EngineResult animation_player_get_socket_transform(
    const AnimationPlayer *player, uint32_t socket_index, Mat4 *out_matrix);

#endif
