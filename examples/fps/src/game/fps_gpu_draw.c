#include "game/fps_gpu_draw.h"
#include "game/fps_gpu_lighting.h"
#include "game/fps_aim.h"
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

static uint32_t weapon_mag_slot(uint32_t weapon_type)
{
    if (weapon_type == FPS_WEAPON_AK47) { return FPS_GPU_MAG_AK47_SLOT; }
    if (weapon_type == FPS_WEAPON_P90) { return FPS_GPU_MAG_P90_SLOT; }
    if (weapon_type == FPS_WEAPON_GLOCK) { return FPS_GPU_MAG_GLOCK_SLOT; }
    if (weapon_type == FPS_WEAPON_SNIPER) { return FPS_GPU_MAG_SNIPER_SLOT; }
    return FPS_GPU_CUBE_SLOT;
}

static AABB3 resolve_room_surface_bounds(const FpsHospitalRoom *room, const FpsWorldSurface *surface)
{
    AABB3 bounds = surface->bounds;
    if (surface->kind != FPS_SURFACE_WALL) { return bounds; }
    Vec3 extents = aabb3_extents(bounds);
    Vec3 center = aabb3_center(bounds);
    if (extents.x > extents.z) {
        bounds.min.y -= FPS_GPU_WALL_Y_OVERLAP;
        bounds.max.y += FPS_GPU_WALL_Y_OVERLAP;
        if (center.z > room->center.z) {
            bounds.max.z = room->center.z + room->extents.z - FPS_GPU_WALL_SEAM_INSET;
        } else {
            bounds.min.z = room->center.z - room->extents.z + FPS_GPU_WALL_SEAM_INSET;
        }
        float x_min_outer = room->center.x - room->extents.x + FPS_GPU_WALL_SEAM_INSET * FPS_F32_TWO;
        float x_max_outer = room->center.x + room->extents.x - FPS_GPU_WALL_SEAM_INSET * FPS_F32_TWO;
        if (bounds.min.x < x_min_outer && x_min_outer < bounds.max.x) { bounds.min.x = x_min_outer; }
        if (bounds.max.x > x_max_outer && x_max_outer > bounds.min.x) { bounds.max.x = x_max_outer; }
    } else {
        float y_overlap = FPS_GPU_WALL_Y_OVERLAP - FPS_GPU_WALL_SEAM_INSET;
        bounds.min.y -= y_overlap;
        bounds.max.y += y_overlap;
        if (center.x > room->center.x) {
            bounds.max.x = room->center.x + room->extents.x - FPS_GPU_WALL_SEAM_INSET;
        } else {
            bounds.min.x = room->center.x - room->extents.x + FPS_GPU_WALL_SEAM_INSET;
        }
        float corner_inset = FPS_HOSPITAL_WALL_HALF_THICK * FPS_F32_HALF;
        float z_min_inner = room->center.z - room->extents.z + corner_inset;
        float z_max_inner = room->center.z + room->extents.z - corner_inset;
        if (bounds.min.z < z_min_inner && z_min_inner < bounds.max.z) { bounds.min.z = z_min_inner; }
        if (bounds.max.z > z_max_inner && z_max_inner > bounds.min.z) { bounds.max.z = z_max_inner; }
    }
    return bounds;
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
        const FpsHospitalRoom *room = &game->hospital.rooms[room_index];
        AABB3 room_bounds = aabb3_create(vec3_create(room->center.x - room->extents.x - FPS_HOSPITAL_WALL_THICK,
            -FPS_HOSPITAL_WALL_THICK, room->center.z - room->extents.z - FPS_HOSPITAL_WALL_THICK),
            vec3_create(room->center.x + room->extents.x + FPS_HOSPITAL_WALL_THICK,
            room->extents.y + FPS_HOSPITAL_WALL_THICK, room->center.z + room->extents.z + FPS_HOSPITAL_WALL_THICK));
        if (room_index > U32_ZERO && !frustum_contains_aabb(&frustum, room_bounds)) { continue; }
        FpsSurfaceList list = {0};
        EngineResult status = fps_surface_query_room(&game->hospital, room_index, &list);
        if (status != ENGINE_RESULT_OK) { return status; }
        for (size_t index = INDEX_FIRST; index < list.count; index += INDEX_STEP) {
            const FpsWorldSurface *surface = &list.entries[index];
            if (!frustum_contains_aabb(&frustum, surface->bounds)) { continue; }
            uint32_t color = surface->kind == FPS_SURFACE_FLOOR ? room_floors[room_index] :
                (surface->kind == FPS_SURFACE_CEILING ? room_ceilings[room_index] : room_walls[room_index]);
            uint32_t slot = FPS_GPU_CUBE_SLOT;
            AABB3 draw_bounds = resolve_room_surface_bounds(room, surface);
            Mat4 model = mat4_from_trs(aabb3_center(draw_bounds), quat_identity(), aabb3_extents(draw_bounds));
            if (surface->kind == FPS_SURFACE_DOOR) {
                uint32_t door = surface->receiver.index;
                if (drawn_doors[door]) { continue; }
                drawn_doors[door] = true;
                slot = FPS_GPU_DOOR_SLOT;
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
            status = fps_gpu_draw_mesh(view, slot, model, color);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
        Vec3 sw_pos = game->room_lights.switch_positions[room_index];
        Vec3 sw_extents = game->room_lights.switch_half_extents[room_index];
        AABB3 sw_box = aabb3_create(vec3_sub(sw_pos, sw_extents), vec3_add(sw_pos, sw_extents));
        if (frustum_contains_aabb(&frustum, sw_box)) {
            Vec3 normal = vec3_zero();
            Vec3 center = room->center;
            float depth = math_min_f32(sw_extents.x, sw_extents.z);
            if (sw_extents.x < sw_extents.z) { normal.x = center.x < sw_pos.x ? -FPS_F32_ONE : FPS_F32_ONE; }
            else { normal.z = center.z < sw_pos.z ? -FPS_F32_ONE : FPS_F32_ONE; }
            Vec3 case_pos = vec3_add(sw_pos, vec3_scale(normal, FPS_GPU_WALL_SEAM_INSET));
            Mat4 sw_model = mat4_from_trs(case_pos, quat_identity(), vec3_scale(sw_extents, FPS_F32_TWO));
            status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, sw_model, FPS_GPU_SWITCH_CASE_COLOR);
            if (status != ENGINE_RESULT_OK) { return status; }
            Vec3 rocker_position = vec3_add(case_pos, vec3_scale(normal, depth));
            Mat4 rocker = mat4_from_trs(rocker_position, quat_identity(), sw_extents);
            uint32_t sw_color = game->room_lights.is_lit[room_index] ? FPS_GPU_SWITCH_LIT_COLOR : FPS_GPU_SWITCH_DARK_COLOR;
            status = fps_gpu_draw_mesh(view, FPS_GPU_CUBE_SLOT, rocker, sw_color);
            if (status != ENGINE_RESULT_OK) { return status; }
        }
    }
    for (uint32_t index = U32_ZERO; index < game->monster_count; index += U32_ONE) {
        const FpsRenderMonster *monster = &game->monsters[index];
        view->thermal_surface.z = monster->health > U32_ZERO ? view->settings.thermal_heat.y : view->settings.thermal_heat.z;
        if (monster->role == FPS_MONSTER_ROLE_TRAINING) {
            view->thermal_surface.z = view->settings.thermal_heat.x;
            if (!monster->is_active) { continue; }
            Mat4 model = mat4_from_trs(monster->position, quat_from_euler(FPS_F32_ZERO,
                math_deg_to_rad_f32(monster->yaw_degrees), FPS_F32_ZERO), vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE));
            AABB3 bounds = aabb3_transform(view->meshes[FPS_GPU_TARGET_SLOT].bounds, model);
            if (!frustum_contains_aabb(&frustum, bounds)) { continue; }
            EngineResult status = fps_gpu_draw_mesh(view, FPS_GPU_TARGET_SLOT, model, FPS_GPU_TARGET_COLOR);
            if (status != ENGINE_RESULT_OK) { return status; }
            continue;
        }
        if (!monster->is_active && (monster->animation.anim_state != FPS_MONSTER_ANIM_STATE_DEATH ||
            (monster->animation.death_duration > FPS_F32_ZERO && monster->animation.anim_time >= monster->animation.death_duration))) { continue; }
        FpsMonsterVisualProfile profile = {0};
        EngineResult profile_status = fps_monster_visuals_get_profile(monster->monster_kind, &profile);
        if (profile_status != ENGINE_RESULT_OK) { return profile_status; }
        AABB3 source_bounds = view->skinned_meshes[FPS_SKINNED_SLOT_ZOMBIE].bounds;
        float source_height = source_bounds.max.y - source_bounds.min.y;
        if (source_height <= MATH_EPSILON_F32) { return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT; }
        float coarse_half = profile.body_height * FPS_F32_TWO;
        Vec3 coarse_extents = vec3_create(coarse_half, coarse_half, coarse_half);
        AABB3 coarse_bounds = aabb3_create(vec3_sub(monster->position, coarse_extents), vec3_add(monster->position, coarse_extents));
        if (!frustum_contains_aabb(&frustum, coarse_bounds)) { continue; }
        bool visible = false;
        EngineResult animation_status = fps_character_animation_monster(view, monster, index, &visible);
        if (animation_status != ENGINE_RESULT_OK) { return animation_status; }
        if (!visible) { continue; }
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
            FpsGpuSkinnedDraw draw = {FPS_SKINNED_SLOT_ZOMBIE, m_slot, model,
                m_col, view->monster_palettes[index], view->zombie_joint_count};
            status = fps_gpu_material_draw_skinned(view, &draw);
            if (status == ENGINE_RESULT_OK && m_slot != FPS_GPU_ZOMBIE_SLOT) {
                status = fps_gpu_draw_mesh(view, m_slot, mat4_mul(model, view->monster_postures[index]), m_col);
            }
        } else {
            status = fps_gpu_draw_mesh(view, m_slot, mat4_mul(model, view->monster_postures[index]), m_col);
        }
        if (status != ENGINE_RESULT_OK) { return status; }
    }
    view->thermal_surface.z = view->settings.thermal_heat.x;
    for (uint32_t i = U32_ZERO; i < FPS_MAGAZINE_POOL_CAPACITY; i += U32_ONE) {
        const FpsDroppedMagazine *mag = &view->magazine_pool.magazines[i];
        if (!mag->is_active) { continue; }
        uint32_t mesh_slot = weapon_mag_slot(mag->weapon_type);
        Mat4 mag_model = mat4_from_trs(mag->position, mag->rotation, vec3_create(FPS_MAGAZINE_PROP_SCALE, FPS_MAGAZINE_PROP_SCALE, FPS_MAGAZINE_PROP_SCALE));
        EngineResult mag_status = fps_gpu_draw_mesh(view, mesh_slot, mag_model, FPS_MAGAZINE_PROP_COLOR);
        if (mag_status != ENGINE_RESULT_OK) { return mag_status; }
    }
    EngineResult lighting_status = fps_gpu_lighting_draw_fixtures(view, game);
    if (lighting_status != ENGINE_RESULT_OK) { return lighting_status; }
    return fps_gpu_draw_items(view, game);
}

EngineResult fps_gpu_draw_weapon(FpsGpuView *view, const FpsRenderSnapshot *game)
{
    if (view == NULL || game == NULL || game->weapons.active_slot >= FPS_WEAPON_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (fps_binoculars_is_active(&game->binoculars) || (game->weapons.active_slot == FPS_WEAPON_SNIPER && game->weapons.aim.blend >= FPS_SCOPE_VIEWMODEL_HIDE_BLEND)) {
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
            FpsGpuSkinnedDraw draw = {FPS_SKINNED_SLOT_ARMS, arms_slot,
                pose.arms, FPS_GPU_ARMS_COLOR, view->arms_palette, view->arms_joint_count};
            status = fps_gpu_material_draw_skinned(view, &draw);
        } else {
            status = fps_gpu_draw_mesh(view, arms_slot, pose.arms, FPS_GPU_ARMS_COLOR);
        }
    }
    if (status == ENGINE_RESULT_OK) {
        status = fps_gpu_draw_mesh(view, FPS_GPU_WEAPON_START + game->weapons.active_slot, pose.model, FPS_VIEW_MESH_COLOR_AK47);
    }
    if (status == ENGINE_RESULT_OK && game->weapons.active_slot != FPS_WEAPON_KNIFE &&
        game->weapons.active_slot != FPS_WEAPON_SHOTGUN) {
        const FpsWeaponSlot *active_slot = &game->weapons.slots[game->weapons.active_slot];
        uint32_t mag_slot = weapon_mag_slot(game->weapons.active_slot);
        if (active_slot->reload.has_magazine) {
            status = fps_gpu_draw_mesh(view, mag_slot, pose.model, FPS_VIEW_MESH_COLOR_AK47);
        }
        if (status == ENGINE_RESULT_OK && active_slot->reload.mag_in_hand) {
            Mat4 hand_mag = mat4_mul(pose.model, mat4_from_translation(vec3_create(
                FPS_F32_ZERO, -FPS_HAND_MAG_OFFSET_Y, -FPS_HAND_MAG_OFFSET_Z)));
            status = fps_gpu_draw_mesh(view, mag_slot, hand_mag, FPS_MAGAZINE_PROP_COLOR);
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
