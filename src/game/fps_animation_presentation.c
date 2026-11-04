#include "game/fps_animation_presentation.h"
#include <math.h>
#include <string.h>
#include "animation/animation_player.h"
#include "animation/two_bone_ik.h"
#include "assets/asset_registry.h"
#include "assets/loader_skeletal_clip.h"
#include "assets/loader_skeleton.h"
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"
#include "game/fps_animation_presentation_defs.h"
#include "game/fps_defs.h"
#include "game/fps_gpu_mesh_assets_defs.h"
#include "renderer/passes_3d/skinned_mesh_pass_defs.h"
#include "math/scalar_ops.h"
struct FpsAnimationPresentation {
    Allocator *allocator;
    AssetManifest manifest;
    AssetRegistry registry;
    const AssetSkeleton *skeletons[U32_TWO];
    const AssetSkeletalClip *clips[FPS_CLIP_COUNT];
    AnimationPlayer *players[U32_TWO][U32_TWO];
    SkeletonPose *blended[U32_TWO];
    float blend_seconds;
    float crawler_pitch_degrees;
    float crawler_lift;
};
static EngineResult acquire_data(FpsAnimationPresentation *context, const char *key, void **out_data)
{
    AssetHandle handle = ASSET_HANDLE_INVALID;
    EngineResult status = asset_registry_acquire_by_name(&context->registry, string_view_from_cstr(key), &handle);
    if (status == ENGINE_RESULT_OK) { status = asset_registry_get_data(&context->registry, handle, out_data); }
    return status;
}
static EngineResult load_settings(FpsAnimationPresentation *context, VfsContext *vfs)
{
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(context->allocator, &store);
    if (status != ENGINE_RESULT_OK) { return status; }
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_ANIMATION_SETTINGS_URI), context->allocator);
    static const ConfigFieldSchema schema[] = {
        {FPS_ANIMATION_BLEND_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, DOUBLE_ZERO, FPS_ANIMATION_MAX_BLEND},
        {FPS_ANIMATION_CRAWLER_PITCH_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, FPS_ANIMATION_CRAWLER_MIN_PITCH, FPS_ANIMATION_CRAWLER_MAX_PITCH},
        {FPS_ANIMATION_CRAWLER_LIFT_KEY, CONFIG_VALUE_TYPE_FLOAT64, true, DOUBLE_ZERO, FPS_ANIMATION_CRAWLER_MAX_LIFT}
    };
    if (status == ENGINE_RESULT_OK) { status = config_schema_validate_section(store, schema, sizeof(schema) / sizeof(schema[INDEX_FIRST])); }
    float *outputs[] = {&context->blend_seconds, &context->crawler_pitch_degrees, &context->crawler_lift};
    for (size_t index = INDEX_FIRST; status == ENGINE_RESULT_OK && index < sizeof(outputs) / sizeof(outputs[INDEX_FIRST]); index += INDEX_STEP) {
        double value = DOUBLE_ZERO;
        status = config_store_get_float64(store, string_view_from_cstr(schema[index].key_path), &value);
        if (status == ENGINE_RESULT_OK) { *outputs[index] = (float)value; }
    }
    engine_result_ignore(config_store_destroy(store));
    return status;
}
EngineResult fps_animation_presentation_crawler_pose(FpsAnimationPresentation *context, float weight, Mat4 *out_transform)
{
    if (context == NULL || out_transform == NULL || !isfinite(weight) || weight < FPS_F32_ZERO || weight > FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_transform = mat4_from_trs(vec3_create(FPS_F32_ZERO, context->crawler_lift * weight, FPS_F32_ZERO),
        quat_from_euler(math_deg_to_rad_f32(context->crawler_pitch_degrees * weight), FPS_F32_ZERO, FPS_F32_ZERO), vec3_one());
    return ENGINE_RESULT_OK;
}
static EngineResult load_assets(FpsAnimationPresentation *context, VfsContext *vfs)
{
    EngineResult status = asset_manifest_create(context->allocator, FPS_ANIMATION_ASSET_CAPACITY, &context->manifest);
    if (status == ENGINE_RESULT_OK) { status = asset_manifest_load_vfs(context->allocator, vfs, string_view_from_cstr(FPS_GPU_ASSET_MANIFEST), &context->manifest); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_create(context->allocator, vfs, &context->manifest, FPS_ANIMATION_ASSET_CAPACITY, &context->registry); }
    AssetLoaderVTable loader = {0};
    if (status == ENGINE_RESULT_OK) { status = loader_skeleton_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&context->registry, &loader); }
    if (status == ENGINE_RESULT_OK) { status = loader_skeletal_clip_create_vtable(&loader); }
    if (status == ENGINE_RESULT_OK) { status = asset_registry_register_loader(&context->registry, &loader); }
    static const char *const skeleton_keys[] = FPS_ANIMATION_SKELETON_KEYS;
    static const char *const clip_keys[] = FPS_ANIMATION_CLIP_KEYS;
    for (uint32_t kind = U32_ZERO; status == ENGINE_RESULT_OK && kind < U32_TWO; kind += U32_ONE) {
        void *data = NULL;
        status = acquire_data(context, skeleton_keys[kind], &data);
        context->skeletons[kind] = data;
        if (status == ENGINE_RESULT_OK && context->skeletons[kind]->joint_count > SKINNED_MESH_MAX_JOINTS) { status = ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < U32_TWO; index += U32_ONE) {
            status = animation_player_create(context->allocator, context->skeletons[kind], &context->players[kind][index]);
            if (status == ENGINE_RESULT_OK) {
                status = skeleton_pose_reset_to_bind(context->players[kind][index]->pose_blend, context->skeletons[kind]);
            }
        }
        if (status == ENGINE_RESULT_OK) { status = skeleton_pose_create(context->allocator, context->skeletons[kind]->joint_count, &context->blended[kind]); }
    }
    for (uint32_t index = U32_ZERO; status == ENGINE_RESULT_OK && index < FPS_CLIP_COUNT; index += U32_ONE) {
        void *data = NULL;
        status = acquire_data(context, clip_keys[index], &data);
        context->clips[index] = data;
        if (status != ENGINE_RESULT_OK) { break; }
        uint32_t kind = index < FPS_CLIP_NPC_IDLE ? U32_ZERO : U32_ONE;
        for (uint32_t track = U32_ZERO; track < context->clips[index]->track_count; track += U32_ONE) {
            if (context->clips[index]->tracks[track].joint_index >= context->skeletons[kind]->joint_count) { status = ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; break; }
        }
    }
    return status;
}
EngineResult fps_animation_presentation_create(Allocator *allocator, VfsContext *vfs, FpsAnimationPresentation **out_context)
{
    if (out_context == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_context = NULL;
    if (allocator == NULL || vfs == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsAnimationPresentation *context = NULL;
    EngineResult status = allocator_alloc_zeroed(allocator, sizeof(*context), _Alignof(FpsAnimationPresentation), (void **)&context);
    if (status != ENGINE_RESULT_OK) { return status; }
    context->allocator = allocator;
    status = load_settings(context, vfs);
    if (status == ENGINE_RESULT_OK) { status = load_assets(context, vfs); }
    if (status != ENGINE_RESULT_OK) { engine_result_ignore(fps_animation_presentation_destroy(context)); return status; }
    *out_context = context;
    return ENGINE_RESULT_OK;
}
EngineResult fps_animation_presentation_destroy(FpsAnimationPresentation *context)
{
    if (context == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    for (uint32_t kind = U32_ZERO; kind < U32_TWO; kind += U32_ONE) {
        for (uint32_t index = U32_ZERO; index < U32_TWO; index += U32_ONE) {
            if (context->players[kind][index] != NULL) { engine_result_ignore(animation_player_destroy(context->players[kind][index])); }
        }
        if (context->blended[kind] != NULL) { engine_result_ignore(skeleton_pose_destroy(context->blended[kind])); }
    }
    if (context->registry.allocator != NULL) { engine_result_ignore(asset_registry_destroy(&context->registry)); }
    if (context->manifest.allocator != NULL) { engine_result_ignore(asset_manifest_destroy(&context->manifest)); }
    return allocator_free(context->allocator, context, sizeof(*context));
}
EngineResult fps_animation_presentation_clip(FpsAnimationPresentation *context, FpsAnimationClip clip, const AssetSkeletalClip **out_clip)
{
    if (out_clip == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_clip = NULL;
    if (context == NULL || (uint32_t)clip >= FPS_CLIP_COUNT) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_clip = context->clips[clip];
    return ENGINE_RESULT_OK;
}
EngineResult fps_animation_presentation_timing(FpsAnimationPresentation *context, FpsMonsterAnimationTiming *out_timing)
{
    if (context == NULL || out_timing == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const AssetSkeletalClip *attack = context->clips[FPS_CLIP_NPC_ATTACK];
    bool found = false;
    FpsMonsterAnimationTiming timing = {0};
    for (uint32_t index = U32_ZERO; index < attack->marker_count; index += U32_ONE) {
        if (strcmp(attack->markers[index].name, FPS_ANIMATION_ATTACK_MARKER_NAME) != I32_ZERO) { continue; }
        if (found) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        found = true;
        timing.attack_marker = attack->markers[index].time_seconds;
    }
    if (!found) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
    timing.attack_duration = attack->duration_seconds;
    timing.hit_duration = context->clips[FPS_CLIP_NPC_HIT]->duration_seconds;
    timing.death_duration = context->clips[FPS_CLIP_NPC_DEATH]->duration_seconds;
    FpsMonsterAnimController validator = {0};
    EngineResult status = fps_monster_anim_set_timing(&validator, &timing);
    if (status == ENGINE_RESULT_OK) { *out_timing = timing; }
    return status;
}
static EngineResult sample_player(AnimationPlayer *player, const AssetSkeletalClip *clip, float seconds, bool loop)
{
    size_t bytes = (size_t)player->skeleton->joint_count * sizeof(JointTransform);
    memcpy(player->pose_current->local_transforms, player->pose_blend->local_transforms, bytes);
    EngineResult status = animation_player_play(player, clip, loop);
    if (status != ENGINE_RESULT_OK) { return status; }
    float time = loop ? fmodf(seconds, clip->duration_seconds) : fminf(seconds, clip->duration_seconds);
    return animation_player_seek(player, time);
}
EngineResult fps_animation_presentation_sample(FpsAnimationPresentation *context, const FpsAnimationSample *sample, const SkeletonPose **out_pose)
{
    if (out_pose == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *out_pose = NULL;
    if (context == NULL || sample == NULL || (uint32_t)sample->clip >= FPS_CLIP_COUNT ||
        (uint32_t)sample->previous_clip >= FPS_CLIP_COUNT || !isfinite(sample->time_seconds) || sample->time_seconds < FLOAT_ZERO ||
        !isfinite(sample->previous_time_seconds) || sample->previous_time_seconds < FLOAT_ZERO ||
        (sample->clip < FPS_CLIP_NPC_IDLE) != (sample->previous_clip < FPS_CLIP_NPC_IDLE)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t kind = sample->clip < FPS_CLIP_NPC_IDLE ? U32_ZERO : U32_ONE;
    AnimationPlayer *current = context->players[kind][U32_ZERO];
    AnimationPlayer *previous = context->players[kind][U32_ONE];
    EngineResult status = sample_player(current, context->clips[sample->clip], sample->time_seconds, sample->loop);
    if (status == ENGINE_RESULT_OK) { status = sample_player(previous, context->clips[sample->previous_clip], sample->previous_time_seconds, true); }
    float weight = context->blend_seconds > FLOAT_ZERO ? fminf(sample->time_seconds / context->blend_seconds, FPS_F32_ONE) : FPS_F32_ONE;
    if (status == ENGINE_RESULT_OK) { status = skeleton_pose_blend(animation_player_get_pose(previous), animation_player_get_pose(current), weight, context->blended[kind]); }
    if (status == ENGINE_RESULT_OK) { status = skeleton_pose_evaluate_globals(context->blended[kind], context->skeletons[kind]); }
    if (status == ENGINE_RESULT_OK) { status = skeleton_pose_evaluate_palette(context->blended[kind], context->skeletons[kind]); }
    if (status == ENGINE_RESULT_OK) { *out_pose = context->blended[kind]; }
    return status;
}

EngineResult fps_animation_presentation_solve_arms_ik(
    FpsAnimationPresentation *context, Vec3 world_target, Quat world_target_rot,
    Mat4 arms_world_transform, float ik_weight)
{
    if (context == NULL || !isfinite(ik_weight) || ik_weight < FPS_F32_ZERO || ik_weight > FPS_F32_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (ik_weight <= MATH_EPSILON_F32) { return ENGINE_RESULT_OK; }
    SkeletonPose *pose = context->blended[U32_ZERO];
    const AssetSkeleton *skel = context->skeletons[U32_ZERO];
    if (pose == NULL || skel == NULL || pose->joint_count <= FPS_ARMS_JOINT_LEFT_HAND) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    Mat4 inv_arms = mat4_identity();
    if (!mat4_inverse(arms_world_transform, &inv_arms)) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    Vec3 local_target = mat4_transform_vec3(inv_arms, world_target);
    Vec3 root_pos = mat4_transform_vec3(pose->global_matrices[FPS_ARMS_JOINT_LEFT_UPPERARM], vec3_zero());
    Vec3 mid_pos = mat4_transform_vec3(pose->global_matrices[FPS_ARMS_JOINT_LEFT_FOREARM], vec3_zero());
    Vec3 end_pos = mat4_transform_vec3(pose->global_matrices[FPS_ARMS_JOINT_LEFT_HAND], vec3_zero());
    TwoBoneIkChain chain = {0};
    EngineResult status = two_bone_ik_init_chain(&chain, root_pos, mid_pos, end_pos);
    if (status != ENGINE_RESULT_OK) { return status; }
    TwoBoneIkTarget target = {0};
    target.target_position = local_target;
    target.pole_vector = vec3_create(-FPS_F32_HALF, -FPS_F32_ONE, FPS_F32_ZERO);
    target.target_wrist_rotation = world_target_rot;
    target.weight = ik_weight;
    TwoBoneIkResult result = {0};
    status = two_bone_ik_solve(&chain, &target, &result);
    if (status == ENGINE_RESULT_OK) {
        status = two_bone_ik_apply_to_pose(pose, skel,
            FPS_ARMS_JOINT_LEFT_UPPERARM, FPS_ARMS_JOINT_LEFT_FOREARM, FPS_ARMS_JOINT_LEFT_HAND, &result);
    }
    if (status == ENGINE_RESULT_OK) {
        status = skeleton_pose_evaluate_palette(pose, skel);
    }
    return status;
}

EngineResult fps_animation_presentation_arms_socket(
    const FpsAnimationPresentation *context, uint32_t socket_index, Mat4 *out_matrix)
{
    if (context == NULL || out_matrix == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    const SkeletonPose *pose = context->blended[U32_ZERO];
    const AssetSkeleton *skel = context->skeletons[U32_ZERO];
    if (pose == NULL || skel == NULL) { return ENGINE_RESULT_ERR_CORRUPT_STATE; }
    return skeleton_pose_get_socket_transform(pose, skel, socket_index, out_matrix);
}
