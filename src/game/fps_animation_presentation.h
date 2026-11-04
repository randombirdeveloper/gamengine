#ifndef GAME_FPS_ANIMATION_PRESENTATION_H
#define GAME_FPS_ANIMATION_PRESENTATION_H
#include "animation/skeleton_pose.h"
#include "vfs/vfs_context.h"
#include "game/fps_monster_animation.h"
typedef enum FpsAnimationClip {
    FPS_CLIP_ARMS_IDLE, FPS_CLIP_ARMS_FIRE, FPS_CLIP_ARMS_EQUIP, FPS_CLIP_ARMS_KNIFE,
    FPS_CLIP_ARMS_RELOAD, FPS_CLIP_ARMS_REACH, FPS_CLIP_ARMS_GRASP, FPS_CLIP_ARMS_RELOAD_TUBE,
    FPS_CLIP_NPC_IDLE, FPS_CLIP_NPC_WALK, FPS_CLIP_NPC_CHASE, FPS_CLIP_NPC_ATTACK,
    FPS_CLIP_NPC_HIT, FPS_CLIP_NPC_DEATH, FPS_CLIP_COUNT
} FpsAnimationClip;
typedef struct FpsAnimationSample {
    FpsAnimationClip clip;
    FpsAnimationClip previous_clip;
    float time_seconds;
    float previous_time_seconds;
    bool loop;
} FpsAnimationSample;
typedef struct FpsAnimationPresentation FpsAnimationPresentation;
ENGINE_NODISCARD EngineResult fps_animation_presentation_create(Allocator *allocator, VfsContext *vfs, FpsAnimationPresentation **out_context);
ENGINE_NODISCARD EngineResult fps_animation_presentation_destroy(FpsAnimationPresentation *context);
ENGINE_NODISCARD EngineResult fps_animation_presentation_sample(FpsAnimationPresentation *context, const FpsAnimationSample *sample, const SkeletonPose **out_pose);
ENGINE_NODISCARD EngineResult fps_animation_presentation_clip(FpsAnimationPresentation *context, FpsAnimationClip clip, const AssetSkeletalClip **out_clip);
ENGINE_NODISCARD EngineResult fps_animation_presentation_timing(FpsAnimationPresentation *context, FpsMonsterAnimationTiming *out_timing);
ENGINE_NODISCARD EngineResult fps_animation_presentation_crawler_pose(FpsAnimationPresentation *context, float weight, Mat4 *out_transform);
ENGINE_NODISCARD EngineResult fps_animation_presentation_solve_arms_ik(
    FpsAnimationPresentation *context, Vec3 world_target, Quat world_target_rot,
    Mat4 arms_world_transform, float ik_weight);
ENGINE_NODISCARD EngineResult fps_animation_presentation_arms_socket(
    const FpsAnimationPresentation *context, uint32_t socket_index, Mat4 *out_matrix);
#endif
