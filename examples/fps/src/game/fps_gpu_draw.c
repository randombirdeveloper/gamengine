#include "game/fps_gpu_draw.h"
#include "game/fps_aim.h"
#include "game/fps_aim_optics.h"
#include "game/fps_scope_overlay_defs.h"
#include "game/fps_character_animation.h"
#include "game/fps_weapon_pose.h"
#include "game/fps_monster_defs.h"
#include <math.h>
#include "game/fps_surface_query.h"
#include "game/fps_hospital_props.h"
#include "game/fps_gpu_draw_items.h"
#include "game/fps_magazine_props_defs.h"
#include "game/fps_view_hud.h"
#include "game/fps_view_mesh_defs.h"
#include "math/mat4.h"
#include "math/quat.h"
#include "math/frustum.h"
#include "math/scalar_ops.h"
#include "renderer/passes_3d/skinned_mesh_pass.h"
#include "renderer/rhi/rhi_uniforms.h"

EngineResult fps_gpu_draw_mesh(FpsGpuView *view, uint32_t slot, Mat4 model, uint32_t color)
{
    const MeshGpu *mesh = &view->meshes[slot];
    FpsGpuObjectUniforms uniforms = {0};
    uniforms.view_projection = view->view_projection;
    uniforms.model = model;
    uniforms.tint = (Vec4){
        (float)((color >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)((color >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)(color & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32, FPS_F32_ONE};
    EngineResult status = rhi_cmd_push_uniforms(&view->commands, RHI_SHADER_STAGE_VERTEX, U32_ZERO, &uniforms, sizeof(uniforms));
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_texture(&view->commands, U32_ZERO, view->albedos[slot]); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(&view->commands, U32_ZERO, view->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_vertex_buffer(&view->commands, U32_ZERO, mesh->vertices, SIZE_ZERO);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_index_buffer(&view->commands, mesh->indices, SIZE_ZERO, RHI_INDEX_32BIT);
    }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw_indexed(&view->commands, mesh->index_count, U32_ONE, U32_ZERO, I32_ZERO, U32_ZERO);
    }
    return status;
}

static uint32_t weapon_mag_slot(uint32_t weapon_type)
{
    if (weapon_type == FPS_WEAPON_AK47) { return FPS_GPU_MAG_AK47_SLOT; }
    if (weapon_type == FPS_WEAPON_P90) { return FPS_GPU_MAG_P90_SLOT; }
    if (weapon_type == FPS_WEAPON_GLOCK) { return FPS_GPU_MAG_GLOCK_SLOT; }
    if (weapon_type == FPS_WEAPON_SNIPER) { return FPS_GPU_MAG_SNIPER_SLOT; }
    return FPS_GPU_CUBE_SLOT;
}

static EngineResult draw_mesh(FpsGpuView *view, uint32_t slot, Mat4 model, uint32_t color)
{
    return fps_gpu_draw_mesh(view, slot, model, color);
}

static EngineResult draw_skinned_mesh(
    FpsGpuView *view, uint32_t skinned_slot, uint32_t albedo_slot, Mat4 model, uint32_t color,
    const Mat4 *palette, uint32_t joint_count)
{
    const MeshGpu *mesh = &view->skinned_meshes[skinned_slot];
    if (!rhi_buffer_handle_is_valid(mesh->vertices) || !rhi_buffer_handle_is_valid(mesh->indices) ||
        !rhi_pipeline_handle_is_valid(view->skinned_pipeline)) {
        return ENGINE_RESULT_ERR_CORRUPT_STATE;
    }
    Vec4 tint = (Vec4){
        (float)((color >> FPS_VIEW_BYTE_SHIFT_RED) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)((color >> FPS_VIEW_BYTE_SHIFT_GREEN) & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32,
        (float)(color & FPS_VIEW_BYTE_MASK) / FPS_VIEW_BYTE_MAX_F32, FPS_F32_ONE};
    SkinnedMeshPassContext pass_ctx = {
        &view->commands, view->skinned_pipeline, view->albedos[albedo_slot], view->sampler, view->view_projection
    };
    SkinnedMeshDrawItem item = {
        mesh->vertices, mesh->indices, mesh->index_count, model, tint, palette, joint_count
    };
    EngineResult status = skinned_mesh_pass_draw(&pass_ctx, &item);
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_bind_pipeline(&view->commands, view->pipeline);
    }
    return status;
}

Mat4 fps_gpu_camera_matrix(const FpsPlayer *player, float aspect, const FpsRenderSettings *settings)
{
    return fps_gpu_camera_matrix_recoil(player, aspect, settings, FPS_F32_ZERO, FPS_F32_ZERO);
}

Mat4 fps_gpu_camera_matrix_from_pose(
    Vec3 eye, Quat orientation, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Quat recoil_q = quat_from_euler(math_deg_to_rad_f32(recoil_pitch), math_deg_to_rad_f32(recoil_yaw), FPS_F32_ZERO);
    Quat final_orientation = quat_normalize(quat_mul(orientation, recoil_q));
    Vec3 forward = quat_rotate_vec3(final_orientation, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    Vec3 up = quat_rotate_vec3(final_orientation, vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO));
    Mat4 camera = mat4_look_at_rh(eye, vec3_add(eye, forward), up);
    Mat4 projection = mat4_perspective_rh_zo(math_deg_to_rad_f32(settings->fov_degrees), aspect,
        settings->near_plane, settings->far_plane);
    projection.m[MAT4_IDX_0] = -projection.m[MAT4_IDX_0];
    return mat4_mul(projection, camera);
}

Mat4 fps_gpu_camera_matrix_snapshot(
    const FpsRenderSnapshot *game, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    Quat ori = game->camera_orientation;
    if (quat_length_sq(ori) < FPS_F32_HALF) {
        float yr = math_deg_to_rad_f32(game->player.yaw_degrees);
        float pr = math_deg_to_rad_f32(game->player.pitch_degrees);
        ori = quat_from_euler(pr, yr, FPS_F32_ZERO);
    }
    FpsRenderSettings eff = *settings;
    if (game->weapons.aim.blend > FLOAT_ZERO) {
        FpsAimWeaponScope scope = (FpsAimWeaponScope)CORE_ZERO_INIT;
        engine_result_ignore(fps_aim_get_default_weapon_scope(game->weapons.active_slot, &scope));
        float mag = fps_aim_optics_magnification(&game->weapons.aim, &scope);
        eff.fov_degrees = fps_aim_optics_effective_fov(settings->fov_degrees, mag);
    }
    return fps_gpu_camera_matrix_from_pose(eye, ori, aspect, &eff, recoil_pitch, recoil_yaw);
}

Mat4 fps_gpu_camera_matrix_recoil(
    const FpsPlayer *player, float aspect, const FpsRenderSettings *settings, float recoil_pitch, float recoil_yaw)
{
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    float yr = math_deg_to_rad_f32(player->yaw_degrees);
    float pr = math_deg_to_rad_f32(player->pitch_degrees);
    Quat ori = quat_from_euler(pr, yr, FPS_F32_ZERO);
    return fps_gpu_camera_matrix_from_pose(eye, ori, aspect, settings, recoil_pitch, recoil_yaw);
}

EngineResult fps_gpu_draw_world(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || view->height == U32_ZERO || view->width == U32_ZERO ||
        game->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->view_projection = fps_gpu_camera_matrix_snapshot(game, (float)view->width / (float)view->height,
        &view->settings, game->weapons.recoil.pitch_degrees, game->weapons.recoil.yaw_degrees);
    Frustum frustum = frustum_from_view_proj(view->view_projection);
    bool drawn_doors[FPS_HOSPITAL_DOOR_COUNT] = {0};
    static const uint32_t room_floors[FPS_HOSPITAL_ROOM_COUNT] = FPS_GPU_ROOM_FLOOR_COLORS;
    static const uint32_t room_walls[FPS_HOSPITAL_ROOM_COUNT] = FPS_GPU_ROOM_WALL_COLORS;
    static const uint32_t room_ceilings[FPS_HOSPITAL_ROOM_COUNT] = FPS_GPU_ROOM_CEILING_COLORS;
    static const uint32_t prop_colors[FPS_HOSPITAL_PROP_MODEL_COUNT] = FPS_GPU_PROP_MODEL_COLORS;
    for (uint32_t room_index = U32_ZERO; room_index < FPS_HOSPITAL_ROOM_COUNT; room_index += U32_ONE) {
        FpsSurfaceList list = {0};
        EngineResult status = fps_surface_query_room(&game->hospital, room_index, &list);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = INDEX_FIRST; index < list.count; index += INDEX_STEP) {
            const FpsWorldSurface *surface = &list.entries[index];
            if (!frustum_contains_aabb(&frustum, surface->bounds)) { continue; }
            uint32_t color = surface->kind == FPS_SURFACE_FLOOR ? room_floors[room_index] :
                (surface->kind == FPS_SURFACE_CEILING ? room_ceilings[room_index] : room_walls[room_index]);
            uint32_t slot = FPS_GPU_CUBE_SLOT;
            Mat4 model = mat4_from_trs(aabb3_center(surface->bounds), quat_identity(), aabb3_extents(surface->bounds));
            if (surface->kind == FPS_SURFACE_DOOR) {
                uint32_t door = surface->receiver.index;
                if (drawn_doors[door]) { continue; }
                drawn_doors[door] = true;
                model = mat4_mul(surface->transform, mat4_from_scale(aabb3_extents(surface->local_bounds)));
                color = game->hospital.doors[door].is_locked ? FPS_GPU_LOCKED_DOOR_COLOR : FPS_GPU_DOOR_COLOR;
            } else if (surface->kind == FPS_SURFACE_PROP && surface->model_kind == FPS_HOSPITAL_PROP_REED_WALL) {
                slot = FPS_GPU_CUBE_SLOT;
                model = mat4_from_trs(aabb3_center(surface->bounds), quat_identity(), aabb3_extents(surface->bounds));
                color = FPS_GPU_REED_WALL_COLOR;
            } else if (surface->kind == FPS_SURFACE_PROP) {
                uint32_t prop_kind = surface->model_kind % FPS_HOSPITAL_PROP_MODEL_COUNT;
                uint32_t prop_slot = FPS_GPU_PROP_START + prop_kind;
                slot = (prop_slot < FPS_GPU_MESH_COUNT) ? prop_slot : FPS_GPU_CUBE_SLOT;
                model = surface->transform;
                color = prop_colors[prop_kind];
            }
            status = draw_mesh(view, slot, model, color);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        const FpsRenderMonster *monster = &game->monsters[index];
        if (monster->role == FPS_MONSTER_ROLE_TRAINING) {
            if (!monster->is_active) { continue; }
            Mat4 model = mat4_from_trs(monster->position, quat_from_euler(FPS_F32_ZERO,
                math_deg_to_rad_f32(monster->yaw_degrees), FPS_F32_ZERO), vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE));
            AABB3 bounds = aabb3_transform(view->meshes[FPS_GPU_TARGET_SLOT].bounds, model);
            if (!frustum_contains_aabb(&frustum, bounds)) { continue; }
            EngineResult status = draw_mesh(view, FPS_GPU_TARGET_SLOT, model, FPS_GPU_TARGET_COLOR);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        bool visible = false;
        EngineResult animation_status = fps_character_animation_monster(view, monster, index, &visible);
        if (animation_status != ENGINE_RESULT_OK) { return animation_status; }
        if (!visible) { continue; }
        FpsMonsterVisualProfile profile = {0};
        EngineResult profile_status = fps_monster_visuals_get_profile(monster->monster_kind, &profile);
        if (profile_status != ENGINE_RESULT_OK) { return profile_status; }
        AABB3 source_bounds = view->skinned_meshes[FPS_SKINNED_SLOT_ZOMBIE].bounds;
        float source_height = source_bounds.max.y - source_bounds.min.y;
        if (source_height <= MATH_EPSILON_F32) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        float scale = profile.body_height / source_height;
        Mat4 model = mat4_from_trs(monster->position, quat_from_euler(FPS_F32_ZERO,
            math_deg_to_rad_f32(monster->yaw_degrees), FPS_F32_ZERO), vec3_create(scale, scale, scale));
        AABB3 bounds = aabb3_transform(source_bounds, mat4_mul(model, view->monster_postures[index]));
        if (!frustum_contains_aabb(&frustum, bounds)) { continue; }
        static const uint32_t m_colors[FPS_MONSTER_KIND_COUNT] = {
            FPS_VIEW_MESH_COLOR_ZOMBIE, FPS_VIEW_MESH_COLOR_CRAWLER, FPS_VIEW_MESH_COLOR_TANK,
            FPS_VIEW_MESH_COLOR_GOLEM, FPS_VIEW_MESH_COLOR_MUTANT, FPS_VIEW_MESH_COLOR_BRUTE};
        static const uint32_t m_slots[FPS_MONSTER_KIND_COUNT] = {
            FPS_GPU_ZOMBIE_SLOT, FPS_GPU_ZOMBIE_SLOT, FPS_GPU_ZOMBIE_SLOT,
            FPS_GPU_KAYAADAM_SLOT, FPS_GPU_MUTANT_SLOT, FPS_GPU_BRUTE_SLOT};
        uint32_t m_kind = monster->monster_kind < FPS_MONSTER_KIND_COUNT ? monster->monster_kind : FPS_MONSTER_ZOMBIE;
        uint32_t m_col = m_colors[m_kind];
        uint32_t m_slot = m_slots[m_kind];
        EngineResult status = ENGINE_RESULT_OK;
        if (view->has_zombie_skinned) {
            status = draw_skinned_mesh(view, FPS_SKINNED_SLOT_ZOMBIE, m_slot, model,
                m_col, view->monster_palettes[index], view->zombie_joint_count);
            if (status == ENGINE_RESULT_OK && m_slot != FPS_GPU_ZOMBIE_SLOT) {
                status = draw_mesh(view, m_slot, mat4_mul(model, view->monster_postures[index]), m_col);
            }
        } else {
            status = draw_mesh(view, m_slot, model, m_col);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    for (uint32_t i = U32_ZERO; i < FPS_MAGAZINE_POOL_CAPACITY; i += U32_ONE) {
        const FpsDroppedMagazine *mag = &view->magazine_pool.magazines[i];
        if (!mag->is_active) { continue; }
        uint32_t mesh_slot = weapon_mag_slot(mag->weapon_type);
        Mat4 mag_model = mat4_from_trs(mag->position, mag->rotation, vec3_create(FPS_MAGAZINE_PROP_SCALE, FPS_MAGAZINE_PROP_SCALE, FPS_MAGAZINE_PROP_SCALE));
        EngineResult mag_status = draw_mesh(view, mesh_slot, mag_model, FPS_MAGAZINE_PROP_COLOR);
        if (mag_status != ENGINE_RESULT_OK) { return mag_status; }
    }
    return fps_gpu_draw_items(view, game);
}

EngineResult fps_gpu_draw_weapon(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || game->weapons.active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (game->throwables.inventory[FPS_THROWABLE_KIND_ROCK] > FPS_U32_ZERO) { return ENGINE_RESULT_OK; }
    if (game->weapons.active_slot == FPS_WEAPON_SNIPER && game->weapons.aim.blend >= FPS_SCOPE_VIEWMODEL_HIDE_BLEND) {
        return ENGINE_RESULT_OK;
    }
    EngineResult animation_status = fps_character_animation_arms(view, game);
    if (animation_status != ENGINE_RESULT_OK) { return animation_status; }
    FpsWeaponPoseRequest request = {&game->player, &game->weapons, game->elapsed_seconds, game->viewmodel_lower_weight, game->camera_orientation};
    FpsWeaponPose pose = {0};
    EngineResult status = fps_weapon_pose_resolve(&request, &pose);
    if (status == ENGINE_RESULT_OK) {
        uint32_t arms_w = (game->weapons.active_slot == FPS_WEAPON_SNIPER) ? FPS_WEAPON_AK47 : game->weapons.active_slot;
        uint32_t arms_slot = FPS_GPU_ARMS_SLOT + arms_w;
        if (view->has_arms_skinned) {
            status = draw_skinned_mesh(view, FPS_SKINNED_SLOT_ARMS, arms_slot,
                pose.arms, FPS_GPU_ARMS_COLOR, view->arms_palette, view->arms_joint_count);
        } else {
            status = draw_mesh(view, arms_slot, pose.arms, FPS_GPU_ARMS_COLOR);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = draw_mesh(view, FPS_GPU_WEAPON_START + game->weapons.active_slot, pose.model, FPS_VIEW_MESH_COLOR_AK47);
    }
    if (status == ENGINE_RESULT_OK && game->weapons.active_slot != FPS_WEAPON_KNIFE &&
        game->weapons.active_slot != FPS_WEAPON_SHOTGUN) {
        const FpsWeaponSlot *active_slot = &game->weapons.slots[game->weapons.active_slot];
        uint32_t mag_slot = weapon_mag_slot(game->weapons.active_slot);
        if (active_slot->reload.has_magazine) {
            status = draw_mesh(view, mag_slot, pose.model, FPS_VIEW_MESH_COLOR_AK47);
        }
        if (status == ENGINE_RESULT_OK && active_slot->reload.mag_in_hand) {
            Mat4 hand_mag = mat4_mul(pose.model, mat4_from_translation(vec3_create(
                FPS_F32_ZERO, -FPS_HAND_MAG_OFFSET_Y, -FPS_HAND_MAG_OFFSET_Z)));
            status = draw_mesh(view, mag_slot, hand_mag, FPS_MAGAZINE_PROP_COLOR);
        }
    }
    return status;
}

EngineResult fps_gpu_draw_hud(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = rhi_cmd_bind_pipeline(&view->commands, view->hud_pipeline);
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_texture(&view->commands, U32_ZERO, view->hud); }
    if (status == ENGINE_RESULT_OK) { status = rhi_cmd_bind_sampler(&view->commands, U32_ZERO, view->sampler); }
    if (status == ENGINE_RESULT_OK) {
        status = rhi_cmd_draw(&view->commands, FPS_GPU_FULLSCREEN_VERTICES, U32_ONE, U32_ZERO, U32_ZERO);
    }
    return status;
}
