#include "game/fps_gpu_draw.h"
#include <math.h>
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_props.h"
#include "game/fps_view_hud.h"
#include "game/fps_view_mesh_defs.h"
#include "math/quat.h"
#include "math/frustum.h"
#include "math/scalar_ops.h"
#include "renderer/rhi/rhi_uniforms.h"

static EngineResult draw_mesh(FpsGpuView *view, uint32_t slot, Mat4 model, uint32_t color)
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

static Mat4 camera_matrix(const FpsPlayer *player, float aspect, const FpsRenderSettings *settings)
{
    float yaw = math_deg_to_rad_f32(player->yaw_degrees);
    float pitch = math_deg_to_rad_f32(player->pitch_degrees);
    Vec3 eye = player->position;
    eye.y += player->current_eye_height;
    Vec3 forward = vec3_create(sinf(yaw) * cosf(pitch), -sinf(pitch), cosf(yaw) * cosf(pitch));
    Mat4 camera = mat4_look_at_rh(eye, vec3_add(eye, forward), vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO));
    Mat4 projection = mat4_perspective_rh_zo(math_deg_to_rad_f32(settings->fov_degrees), aspect,
        settings->near_plane, settings->far_plane);
    projection.m[MAT4_IDX_0] = -projection.m[MAT4_IDX_0];
    return mat4_mul(projection, camera);
}

EngineResult fps_gpu_draw_world(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || view->height == U32_ZERO || view->width == U32_ZERO ||
        game->monster_count > FPS_MONSTER_MAX_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->view_projection = camera_matrix(&game->player, (float)view->width / (float)view->height, &view->settings);
    Frustum frustum = frustum_from_view_proj(view->view_projection);
    for (uint32_t room_index = U32_ZERO; room_index < FPS_HOSPITAL_ROOM_COUNT; room_index += U32_ONE) {
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = SIZE_ZERO;
        EngineResult status = fps_hospital_room_solids(&game->hospital, room_index, solids, &count);
        if (status != ENGINE_RESULT_OK) { return status; }
        size_t wall_count = game->hospital.has_props ? count - FPS_HOSPITAL_PROP_KIND_COUNT : count;
        for (size_t solid_index = INDEX_FIRST; solid_index < wall_count; solid_index += INDEX_STEP) {
            if (!frustum_contains_aabb(&frustum, solids[solid_index])) { continue; }
            Mat4 model = mat4_from_trs(aabb3_center(solids[solid_index]), quat_identity(), aabb3_extents(solids[solid_index]));
            uint32_t color = solid_index < FPS_HOSPITAL_WALL_START ? FPS_VIEW_COLOR_FLOOR_A : FPS_VIEW_COLOR_WALL_BASE;
            uint32_t door = fps_hospital_solid_door_index(&game->hospital, solids[solid_index]);
            if (door < FPS_HOSPITAL_DOOR_COUNT) {
                color = game->hospital.doors[door].is_locked ? FPS_GPU_LOCKED_DOOR_COLOR : FPS_GPU_DOOR_COLOR;
            }
            status = draw_mesh(view, FPS_GPU_CUBE_SLOT, model, color);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        if (game->hospital.has_props) {
            for (uint32_t kind = U32_ZERO; kind < FPS_HOSPITAL_PROP_KIND_COUNT; kind += U32_ONE) {
                Mat4 model = {0};
                AABB3 bounds = {0};
                status = fps_hospital_prop_geometry(&game->hospital, room_index, kind, &model, &bounds);
                if (status != ENGINE_RESULT_OK) { return status; }
                if (!frustum_contains_aabb(&frustum, bounds)) { continue; }
                status = draw_mesh(view, FPS_GPU_PROP_START + kind, model, FPS_GPU_PROP_COLOR);
                if (status != ENGINE_RESULT_OK) { return status; }
            }
        }
    }
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        const FpsRenderMonster *monster = &game->monsters[index];
        if (!monster->is_active) { continue; }
        float scale = FPS_VIEW_MESH_SCALE_ZOMBIE;
        if (monster->monster_kind == FPS_MONSTER_CRAWLER) { scale = FPS_HEIGHT_CROUCH; }
        if (monster->monster_kind == FPS_MONSTER_TANK) { scale *= FPS_F32_ONE + FPS_F32_HALF; }
        Mat4 model = mat4_from_trs(monster->position, quat_from_euler(FPS_F32_ZERO,
            math_deg_to_rad_f32(monster->yaw_degrees), FPS_F32_ZERO), vec3_create(scale, scale, scale));
        AABB3 bounds = aabb3_transform(view->meshes[FPS_GPU_ZOMBIE_SLOT].bounds, model);
        if (!frustum_contains_aabb(&frustum, bounds)) { continue; }
        EngineResult status = draw_mesh(view, FPS_GPU_ZOMBIE_SLOT, model, FPS_VIEW_MESH_COLOR_ZOMBIE);
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_gpu_draw_weapon(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || game->weapons.active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float yaw = math_deg_to_rad_f32(game->player.yaw_degrees);
    float pitch = math_deg_to_rad_f32(game->player.pitch_degrees);
    const FpsViewmodelProfile *profile = &view->settings.weapons[game->weapons.active_slot];
    Quat camera_rotation = quat_from_euler(pitch, yaw, FPS_F32_ZERO);
    Vec4 motion = view->settings.viewmodel_motion;
    float recoil = math_clamp_f32(game->weapons.recoil_kick * motion.z, FPS_F32_ZERO, FPS_F32_HALF);
    float reload_roll = game->weapons.slots[game->weapons.active_slot].is_reloading ? math_deg_to_rad_f32(motion.w) : FPS_F32_ZERO;
    Quat weapon_rotation = quat_mul(camera_rotation, quat_from_euler(-recoil, FPS_F32_ZERO, reload_roll));
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    Vec3 movement = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -recoil);
    if (game->player.is_moving) {
        movement.x = sinf(game->elapsed_seconds * motion.x) * motion.y;
        movement.y = fabsf(cosf(game->elapsed_seconds * motion.x)) * motion.y;
    }
    eye = vec3_add(eye, quat_rotate_vec3(camera_rotation, movement));
    EngineResult status = draw_mesh(view, FPS_GPU_ARMS_SLOT + game->weapons.active_slot,
        mat4_from_trs(eye, weapon_rotation, vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE)), FPS_GPU_ARMS_COLOR);
    if (status != ENGINE_RESULT_OK) { return status; }
    Vec3 position = vec3_add(eye, quat_rotate_vec3(weapon_rotation, profile->offset));
    Quat asset_rotation = quat_from_euler(math_deg_to_rad_f32(profile->rotation_degrees.x),
        math_deg_to_rad_f32(profile->rotation_degrees.y), math_deg_to_rad_f32(profile->rotation_degrees.z));
    Mat4 model = mat4_from_trs(position, quat_mul(weapon_rotation, asset_rotation),
        vec3_create(profile->scale, profile->scale, profile->scale));
    return draw_mesh(view, FPS_GPU_WEAPON_START + game->weapons.active_slot, model, FPS_VIEW_MESH_COLOR_AK47);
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
