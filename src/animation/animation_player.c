#include "animation/animation_player.h"
#include <math.h>
#include <string.h>
#include "animation/animation_defs.h"
#include "animation/animation_player_defs.h"
#include "animation/clip_sampler.h"
#include "core/core_defs.h"

ENGINE_NODISCARD EngineResult animation_player_create(
    Allocator *allocator, const AssetSkeleton *skeleton, AnimationPlayer **out_player)
{
    if (allocator == NULL || skeleton == NULL || skeleton->joint_count == COUNT_ZERO || out_player == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_player = NULL;
    AnimationPlayer *player = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(AnimationPlayer), _Alignof(AnimationPlayer), (void **)&player);
    if (res != ENGINE_RESULT_OK) { return res; }

    uint32_t jc = skeleton->joint_count;
    res = skeleton_pose_create(allocator, jc, &player->pose_current);
    if (res == ENGINE_RESULT_OK) {
        res = skeleton_pose_create(allocator, jc, &player->pose_blend);
    }
    if (res == ENGINE_RESULT_OK) {
        res = skeleton_pose_create(allocator, jc, &player->pose_final);
    }
    if (res != ENGINE_RESULT_OK) {
        if (player->pose_blend != NULL) { engine_result_ignore(skeleton_pose_destroy(player->pose_blend)); }
        if (player->pose_current != NULL) { engine_result_ignore(skeleton_pose_destroy(player->pose_current)); }
        engine_result_ignore(allocator_free(allocator, player, sizeof(AnimationPlayer)));
        return res;
    }
    player->allocator = allocator;
    player->skeleton = skeleton;
    player->playback_speed = ANIMATION_PLAYER_SPEED_DEFAULT;
    *out_player = player;
    return ENGINE_RESULT_OK;
}

EngineResult animation_player_destroy(AnimationPlayer *player)
{
    if (player == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Allocator *alloc = player->allocator;
    if (player->pose_final != NULL) { engine_result_ignore(skeleton_pose_destroy(player->pose_final)); }
    if (player->pose_blend != NULL) { engine_result_ignore(skeleton_pose_destroy(player->pose_blend)); }
    if (player->pose_current != NULL) { engine_result_ignore(skeleton_pose_destroy(player->pose_current)); }
    return allocator_free(alloc, player, sizeof(AnimationPlayer));
}

static void evaluate_final_pose(AnimationPlayer *player)
{
    if (player->current_clip == NULL) { return; }
    engine_result_ignore(clip_sampler_sample_clip(player->current_clip, player->current_time, player->pose_current));
    if (player->is_blending && player->blend_clip != NULL) {
        engine_result_ignore(clip_sampler_sample_clip(player->blend_clip, player->blend_time, player->pose_blend));
        engine_result_ignore(skeleton_pose_blend(player->pose_current, player->pose_blend, player->blend_weight, player->pose_final));
    } else {
        size_t bytes = (size_t)player->skeleton->joint_count * sizeof(JointTransform);
        memcpy(player->pose_final->local_transforms, player->pose_current->local_transforms, bytes);
    }
    engine_result_ignore(skeleton_pose_evaluate_globals(player->pose_final, player->skeleton));
    engine_result_ignore(skeleton_pose_evaluate_palette(player->pose_final, player->skeleton));
}

EngineResult animation_player_play(AnimationPlayer *player, const AssetSkeletalClip *clip, bool loop)
{
    if (player == NULL || clip == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    player->current_clip = clip;
    player->current_time = ANIMATION_PLAYER_TIME_ZERO;
    player->looping = loop;
    player->blend_clip = NULL;
    player->is_blending = false;
    player->blend_weight = ANIMATION_PLAYER_TIME_ZERO;
    evaluate_final_pose(player);
    return ENGINE_RESULT_OK;
}

EngineResult animation_player_crossfade(
    AnimationPlayer *player, const AssetSkeletalClip *next_clip, float blend_duration, bool loop)
{
    if (player == NULL || next_clip == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (player->current_clip == NULL || blend_duration <= ANIMATION_PLAYER_TIME_ZERO) {
        return animation_player_play(player, next_clip, loop);
    }
    player->blend_clip = next_clip;
    player->blend_time = ANIMATION_PLAYER_TIME_ZERO;
    player->blend_duration = blend_duration;
    player->blend_looping = loop;
    player->blend_weight = ANIMATION_PLAYER_TIME_ZERO;
    player->is_blending = true;
    return ENGINE_RESULT_OK;
}

EngineResult animation_player_update_fixed_step(
    AnimationPlayer *player, float delta_time, ClipEventBuffer *out_events)
{
    if (player == NULL || !isfinite(delta_time)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    if (out_events != NULL) { out_events->count = COUNT_ZERO; }
    if (player->current_clip == NULL) { return ENGINE_RESULT_OK; }

    float dt = delta_time * player->playback_speed;
    float prev_t = player->current_time;
    float next_t = prev_t + dt;
    float dur = player->current_clip->duration_seconds;
    bool looped = false;
    if (dur > ANIMATION_PLAYER_TIME_ZERO && next_t >= dur) {
        if (player->looping) {
            next_t = fmodf(next_t, dur);
            looped = true;
        } else {
            next_t = dur;
        }
    }
    player->current_time = next_t;
    if (out_events != NULL) {
        engine_result_ignore(clip_events_collect(player->current_clip, prev_t, next_t, looped, out_events));
    }
    if (player->is_blending && player->blend_clip != NULL) {
        float b_next = player->blend_time + dt;
        float b_dur = player->blend_clip->duration_seconds;
        if (b_dur > ANIMATION_PLAYER_TIME_ZERO && b_next >= b_dur) {
            b_next = player->blend_looping ? fmodf(b_next, b_dur) : b_dur;
        }
        player->blend_time = b_next;
        if (player->blend_duration > ANIMATION_PLAYER_TIME_ZERO) {
            player->blend_weight += dt / player->blend_duration;
        } else {
            player->blend_weight = ANIMATION_PLAYER_BLEND_COMPLETE;
        }
        if (player->blend_weight >= ANIMATION_PLAYER_BLEND_COMPLETE) {
            player->current_clip = player->blend_clip;
            player->current_time = player->blend_time;
            player->looping = player->blend_looping;
            player->blend_clip = NULL;
            player->is_blending = false;
            player->blend_weight = ANIMATION_PLAYER_TIME_ZERO;
        }
    }
    evaluate_final_pose(player);
    return ENGINE_RESULT_OK;
}

EngineResult animation_player_seek(AnimationPlayer *player, float target_time)
{
    if (player == NULL || player->current_clip == NULL || !isfinite(target_time)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float dur = player->current_clip->duration_seconds;
    player->current_time = fminf(fmaxf(target_time, ANIMATION_PLAYER_TIME_ZERO), dur);
    evaluate_final_pose(player);
    return ENGINE_RESULT_OK;
}

const SkeletonPose *animation_player_get_pose(const AnimationPlayer *player)
{
    if (player == NULL) { return NULL; }
    return player->pose_final;
}

EngineResult animation_player_get_palette(
    const AnimationPlayer *player, const Mat4 **out_matrices, uint32_t *out_count)
{
    if (player == NULL || out_matrices == NULL || out_count == NULL || player->pose_final == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_matrices = player->pose_final->palette_matrices;
    *out_count = player->skeleton->joint_count;
    return ENGINE_RESULT_OK;
}

EngineResult animation_player_get_socket_transform(
    const AnimationPlayer *player, uint32_t socket_index, Mat4 *out_matrix)
{
    if (player == NULL || out_matrix == NULL || player->skeleton == NULL || player->pose_final == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    return skeleton_pose_get_socket_transform(player->pose_final, player->skeleton, socket_index, out_matrix);
}
