#include "game/fps_character_animation.h"
#include "game/fps_monster_anim_procedural.h"
#include "game/fps_weapon_pose.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "math/scalar_ops.h"

static FpsAnimationClip monster_clip(uint32_t state)
{
    switch (state) {
        case FPS_MONSTER_ANIM_STATE_CHASE: return FPS_CLIP_NPC_CHASE;
        case FPS_MONSTER_ANIM_STATE_ATTACK: return FPS_CLIP_NPC_ATTACK;
        case FPS_MONSTER_ANIM_STATE_HIT: return FPS_CLIP_NPC_HIT;
        case FPS_MONSTER_ANIM_STATE_DEATH: return FPS_CLIP_NPC_DEATH;
        default: return FPS_CLIP_NPC_IDLE;
    }
}

EngineResult fps_character_animation_monster(FpsGpuView *view, const FpsRenderMonster *monster, uint32_t index, bool *out_visible)
{
    if (view == NULL || monster == NULL || out_visible == NULL || index >= FPS_MONSTER_MAX_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_visible = monster->is_active;
    if (!monster->is_active && monster->animation.anim_state != FPS_MONSTER_ANIM_STATE_DEATH) {
        return ENGINE_RESULT_OK;
    }
    FpsAnimationClip clip = monster_clip(monster->animation.anim_state);
    const AssetSkeletalClip *asset = NULL;
    EngineResult status = fps_animation_presentation_clip(view->animation, clip, &asset);
    if (status != ENGINE_RESULT_OK) { return status; }
    if (!monster->is_active) {
        *out_visible = monster->animation.anim_state == FPS_MONSTER_ANIM_STATE_DEATH && monster->animation.anim_time < asset->duration_seconds;
        if (!*out_visible) { return ENGINE_RESULT_OK; }
    }
    FpsAnimationSample sample = {clip, monster_clip(monster->animation.previous_state), monster->animation.anim_time,
        monster->animation.previous_time + monster->animation.anim_time,
        clip == FPS_CLIP_NPC_IDLE || clip == FPS_CLIP_NPC_CHASE || clip == FPS_CLIP_NPC_WALK};
    const SkeletonPose *pose = NULL;
    status = fps_animation_presentation_sample(view->animation, &sample, &pose);
    Mat4 posture = mat4_identity();
    if (status == ENGINE_RESULT_OK && monster->monster_kind == FPS_MONSTER_CRAWLER) {
        float weight = clip == FPS_CLIP_NPC_DEATH ? FPS_F32_ONE - fminf(monster->animation.anim_time / asset->duration_seconds, FPS_F32_ONE) : FPS_F32_ONE;
        status = fps_animation_presentation_crawler_pose(view->animation, weight, &posture);
    }
    if (status == ENGINE_RESULT_OK) {
        Mat4 proc_posture = mat4_identity();
        EngineResult proc_status = fps_monster_anim_procedural_compute(
            monster->monster_kind, monster->animation.anim_state,
            monster->animation.anim_time, asset->duration_seconds, &proc_posture);
        if (proc_status == ENGINE_RESULT_OK) {
            if (monster->monster_kind == FPS_MONSTER_CRAWLER) {
                posture = (clip == FPS_CLIP_NPC_DEATH) ? mat4_mul(posture, proc_posture) : mat4_mul(proc_posture, posture);
            } else {
                posture = proc_posture;
            }
        }
    }
    if (status == ENGINE_RESULT_OK) {
        view->monster_postures[index] = posture;
        view->zombie_joint_count = pose->joint_count;
        for (uint32_t joint = U32_ZERO; joint < pose->joint_count; joint += U32_ONE) {
            view->monster_palettes[index][joint] = mat4_mul(posture, pose->palette_matrices[joint]);
        }
    }
    return status;
}

EngineResult fps_character_animation_arms(FpsGpuView *view, const FpsRenderSnapshot *snapshot)
{
    if (view == NULL || snapshot == NULL || snapshot->weapons.active_slot >= FPS_WEAPON_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const FpsViewmodelAnimState *state = &snapshot->weapons.vm_anim;
    const FpsReloadState *reload = &snapshot->weapons.slots[snapshot->weapons.active_slot].reload;
    const FpsRenderHandInteraction *hand = &snapshot->hand_interaction;
    FpsAnimationClip clip = (snapshot->weapons.active_slot == FPS_WEAPON_KNIFE) ? FPS_CLIP_ARMS_KNIFE : FPS_CLIP_ARMS_IDLE;
    switch (state->state) {
        case FPS_VM_ANIM_STATE_FIRE: clip = FPS_CLIP_ARMS_FIRE; break;
        case FPS_VM_ANIM_STATE_EQUIP: clip = FPS_CLIP_ARMS_EQUIP; break;
        case FPS_VM_ANIM_STATE_SWING: clip = FPS_CLIP_ARMS_KNIFE; break;
        case FPS_VM_ANIM_STATE_RELOAD:
            clip = reload->reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE ? FPS_CLIP_ARMS_RELOAD_TUBE : FPS_CLIP_ARMS_RELOAD;
            break;
        default: break;
    }
    if (hand->has_active_target && hand->phase != FPS_HAND_PHASE_IDLE) {
        if (hand->phase == FPS_HAND_PHASE_REACHING || hand->phase == FPS_HAND_PHASE_RELEASING) {
            clip = FPS_CLIP_ARMS_REACH;
        } else {
            clip = FPS_CLIP_ARMS_GRASP;
        }
    }
    const AssetSkeletalClip *asset = NULL;
    EngineResult status = fps_animation_presentation_clip(view->animation, clip, &asset);
    if (status != ENGINE_RESULT_OK) { return status; }
    float time = state->duration > FPS_F32_ZERO && clip != FPS_CLIP_ARMS_IDLE ?
        state->anim_time / state->duration * asset->duration_seconds : snapshot->elapsed_seconds;
    if (clip == FPS_CLIP_ARMS_KNIFE && state->state != FPS_VM_ANIM_STATE_SWING && state->state != FPS_VM_ANIM_STATE_EQUIP) {
        time = FPS_F32_ZERO;
    } else if (state->state == FPS_VM_ANIM_STATE_RELOAD) {
        time = reload->elapsed;
        if (reload->reload_type == FPS_RELOAD_TYPE_SHOTGUN_TUBE) {
            time = reload->timer;
            if (reload->stage != FPS_RELOAD_STAGE_LOWER) { time += reload->timeline.stages[FPS_RELOAD_STAGE_LOWER]; }
            if (reload->stage == FPS_RELOAD_STAGE_READY) { time += reload->timeline.stages[FPS_RELOAD_STAGE_INSERT]; }
        }
    } else if (hand->has_active_target && hand->phase != FPS_HAND_PHASE_IDLE) {
        float norm_t = (hand->phase_duration > FPS_F32_ZERO) ? hand->phase_timer / hand->phase_duration : FPS_F32_ZERO;
        if (hand->phase == FPS_HAND_PHASE_RELEASING) { norm_t = FPS_F32_ONE - norm_t; }
        time = math_clamp_f32(norm_t, FPS_F32_ZERO, FPS_F32_ONE) * asset->duration_seconds;
    }
    FpsAnimationSample sample = {clip, FPS_CLIP_ARMS_IDLE, time, snapshot->elapsed_seconds, clip == FPS_CLIP_ARMS_IDLE};
    if (clip == FPS_CLIP_ARMS_KNIFE && state->state == FPS_VM_ANIM_STATE_IDLE) {
        sample.previous_clip = clip;
        sample.previous_time_seconds = time;
    }
    const SkeletonPose *pose = NULL;
    status = fps_animation_presentation_sample(view->animation, &sample, &pose);
    if (status == ENGINE_RESULT_OK && hand->has_active_target && hand->ik_weight > FPS_F32_ZERO) {
        FpsWeaponPoseRequest request = {&snapshot->player, &snapshot->weapons, snapshot->elapsed_seconds,
            snapshot->viewmodel_lower_weight, snapshot->camera_orientation};
        FpsWeaponPose weapon_pose = {0};
        status = fps_weapon_pose_resolve(&request, &weapon_pose);
        if (status == ENGINE_RESULT_OK) {
            status = fps_animation_presentation_solve_arms_ik(view->animation, hand->handle_world_target,
                hand->handle_world_rotation, weapon_pose.arms, hand->ik_weight);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        view->arms_joint_count = pose->joint_count;
        memcpy(view->arms_palette, pose->palette_matrices, (size_t)pose->joint_count * sizeof(Mat4));
    }
    return status;
}
