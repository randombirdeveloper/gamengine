#include "game/fps_view.h"
#include "game/fps_view_types.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_build_wall.h"
#include "game/fps_build_fragments.h"
#include "game/fps_build_wall_defs.h"
#include "game/fps_view_hud.h"
#include "game/fps_view_mesh.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_monster_defs.h"
#include "game/fps_view_raster.h"
#include "memory/memory_defs.h"
#include "renderer/sw3d/sw3d_raster.h"

void fps_view_load_assets(FpsView *view, VfsContext *vfs)
{
    if (view == NULL || vfs == NULL) {
        return;
    }
    if (view->zombie_mesh == NULL) {
        engine_result_ignore(fps_view_mesh_load_vfs(view->allocator, vfs, FPS_PATH_ZOMBIE_OBJ, &view->zombie_mesh));
    }
    if (view->ak47_mesh == NULL) {
        engine_result_ignore(fps_view_mesh_load_vfs(view->allocator, vfs, FPS_PATH_AK47_OBJ, &view->ak47_mesh));
    }
    if (view->door_mesh == NULL) {
        engine_result_ignore(fps_view_mesh_load_vfs(view->allocator, vfs, FPS_PATH_DOOR_OBJ, &view->door_mesh));
    }
    if (view->char_mesh == NULL) {
        engine_result_ignore(fps_view_mesh_load_vfs(view->allocator, vfs, FPS_PATH_CHAR_OBJ, &view->char_mesh));
    }
    if (view->target_mesh == NULL) {
        engine_result_ignore(fps_view_mesh_load_vfs(view->allocator, vfs, FPS_PATH_TARGET_OBJ, &view->target_mesh));
    }
}

static void render_hospital_rooms(FpsView *v, const FpsViewCamera *cam, const FpsHospital *hosp)
{
    for (uint32_t room_index = U32_ZERO; room_index < FPS_HOSPITAL_ROOM_COUNT; room_index += U32_ONE) {
        AABB3 solids[FPS_HOSPITAL_SOLID_CAPACITY] = {0};
        size_t count = SIZE_ZERO;
        if (fps_hospital_room_solids(hosp, room_index, solids, &count) != ENGINE_RESULT_OK) {
            continue;
        }
        for (size_t solid_index = SIZE_ZERO; solid_index < count; solid_index += INDEX_STEP) {
            uint32_t color = solid_index == FPS_HOSPITAL_FLOOR_SOLID ? FPS_VIEW_COLOR_FLOOR_A :
                (solid_index == FPS_HOSPITAL_CEILING_SOLID ? FPS_VIEW_COLOR_SKY_BOTTOM : FPS_VIEW_COLOR_WALL_BASE);
            fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam,
                aabb3_center(solids[solid_index]), aabb3_extents(solids[solid_index]), color);
        }
    }
}

static void render_world_items(FpsView *v, const FpsViewCamera *cam, const FpsRenderSnapshot *game)
{
    for (uint32_t i = U32_ZERO; i < FPS_BUILD_WALL_CAPACITY; i += U32_ONE) {
        const FpsBuildWall *wall = &game->build_walls.walls[i];
        if (!wall->is_active && wall->collapse_seconds <= FPS_F32_ZERO) { continue; }
        for (uint32_t fragment = U32_ZERO; fragment < FPS_BUILD_FRAGMENT_COUNT; fragment += U32_ONE) {
            FpsBuildFragment piece = {0};
            if (fps_build_fragments_query(&game->build_walls, i, fragment, &piece) != ENGINE_RESULT_OK || !piece.visible) { continue; }
            float rad = wall->yaw_degrees * FPS_VIEW_DEG_TO_RAD;
            float cosine = fabsf(cosf(rad));
            float sine = fabsf(sinf(rad));
            Vec3 size = vec3_create(piece.scale.x * cosine + piece.scale.z * sine,
                piece.scale.y, piece.scale.x * sine + piece.scale.z * cosine);
            fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, piece.position, size, piece.color);
        }
    }
    for (uint32_t c = U32_ZERO; c < FPS_THROWABLE_SMOKE_CLOUD_CAPACITY; c += U32_ONE) {
        const FpsSmokeCloud *cloud = &game->throwables.clouds[c];
        if (!cloud->is_active || cloud->radius <= FPS_VIEW_F32_ZERO) {
            continue;
        }
        Vec3 c_sz = {cloud->radius * FPS_VIEW_F32_TWO, cloud->radius, cloud->radius * FPS_VIEW_F32_TWO};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, cloud->position, c_sz, FPS_VIEW_COLOR_SMOKE_CLOUD);
    }
}

static void render_monsters(FpsView *v, const FpsViewCamera *cam, const FpsRenderSnapshot *game)
{
    Sw3dTarget target;
    sw3d_target_init(&target, v->pixels, v->depth_buffer, cam->width, cam->height);
    Sw3dCamera sc;
    sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
    Vec3 light = vec3_normalize(vec3_create(FPS_VIEW_MESH_LIGHT_X, FPS_VIEW_MESH_LIGHT_Y, FPS_VIEW_MESH_LIGHT_Z));

    for (uint32_t m = U32_ZERO; m < game->monster_count; m += U32_ONE) {
        const FpsRenderMonster *mon = &game->monsters[m];
        if (!mon->is_active) {
            continue;
        }
        fps_view_raster_draw_shadow(v->pixels, v->depth_buffer, cam, mon->position, FPS_VIEW_SHADOW_RAD_X, FPS_VIEW_SHADOW_RAD_Z);
        if (mon->role == FPS_MONSTER_ROLE_TRAINING) {
            if (v->target_mesh != NULL) {
                Vec3 scale = {FPS_VIEW_MESH_SCALE_TARGET, FPS_VIEW_MESH_SCALE_TARGET, FPS_VIEW_MESH_SCALE_TARGET};
                fps_view_mesh_draw(&target, &sc, v->target_mesh, mon->position, mon->yaw_degrees, FPS_VIEW_F32_ZERO, scale, FPS_VIEW_MESH_COLOR_TARGET, light);
            } else {
                Vec3 b_sz = {FPS_VIEW_TARGET_SZ_X, FPS_VIEW_TARGET_SZ_Y, FPS_VIEW_TARGET_SZ_Z};
                Vec3 b_pos = mon->position;
                b_pos.y += b_sz.y * FPS_VIEW_HALF_FACTOR;
                fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, b_pos, b_sz, FPS_VIEW_COLOR_TARGET_BODY);
            }
            fps_view_hud_draw_enemy_health(v->pixels, v->depth_buffer, cam, mon->position, mon->health, mon->max_health);
            continue;
        }

        uint32_t body_col = (mon->monster_kind == FPS_MONSTER_TANK) ? FPS_VIEW_COLOR_TANK_BODY : ((mon->monster_kind == FPS_MONSTER_CRAWLER) ? FPS_VIEW_COLOR_CRAWLER_BODY : FPS_VIEW_COLOR_ZOMBIE_BODY);
        if (v->zombie_mesh != NULL) {
            Vec3 scale = {FPS_VIEW_MESH_SCALE_ZOMBIE, FPS_VIEW_MESH_SCALE_ZOMBIE, FPS_VIEW_MESH_SCALE_ZOMBIE};
            fps_view_mesh_draw(&target, &sc, v->zombie_mesh, mon->position, mon->yaw_degrees, FPS_VIEW_F32_ZERO, scale, body_col, light);
        } else {
            Vec3 b_sz = (mon->monster_kind == FPS_MONSTER_TANK) ? (Vec3){FPS_VIEW_TANK_SZ_X, FPS_VIEW_TANK_SZ_Y, FPS_VIEW_TANK_SZ_Z} : ((mon->monster_kind == FPS_MONSTER_CRAWLER) ? (Vec3){FPS_VIEW_CRAWLER_SZ_X, FPS_VIEW_CRAWLER_SZ_Y, FPS_VIEW_CRAWLER_SZ_Z} : (Vec3){FPS_VIEW_ZOMBIE_SZ_X, FPS_VIEW_ZOMBIE_SZ_Y, FPS_VIEW_ZOMBIE_SZ_Z});
            Vec3 b_pos = mon->position;
            b_pos.y += b_sz.y * FPS_VIEW_HALF_FACTOR;
            fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, b_pos, b_sz, body_col);
            Vec3 h_pos = mon->position;
            h_pos.y += b_sz.y + FPS_VIEW_HEAD_OFFSET_Y;
            Vec3 h_sz = {FPS_VIEW_HEAD_SZ, FPS_VIEW_HEAD_SZ, FPS_VIEW_HEAD_SZ};
            fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, h_pos, h_sz, FPS_VIEW_COLOR_ZOMBIE_HEAD);
        }

        fps_view_hud_draw_enemy_health(v->pixels, v->depth_buffer, cam, mon->position, mon->health, mon->max_health);
    }
}

static void render_viewmodel(FpsView *v, const FpsViewCamera *cam, const FpsRenderSnapshot *game)
{
    if (game->player.camera_mode == FPS_CAMERA_THIRD_PERSON) {
        if (v->char_mesh != NULL) {
            Sw3dTarget target;
            sw3d_target_init(&target, v->pixels, v->depth_buffer, cam->width, cam->height);
            Sw3dCamera sc;
            sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
            Vec3 light = vec3_normalize(vec3_create(FPS_VIEW_MESH_LIGHT_X, FPS_VIEW_MESH_LIGHT_Y, FPS_VIEW_MESH_LIGHT_Z));
            Vec3 c_scale = {FPS_VIEW_MESH_SCALE_CHAR, FPS_VIEW_MESH_SCALE_CHAR, FPS_VIEW_MESH_SCALE_CHAR};
            fps_view_mesh_draw(&target, &sc, v->char_mesh, game->player.position, game->player.yaw_degrees, FPS_VIEW_F32_ZERO, c_scale, FPS_VIEW_MESH_COLOR_CHAR, light);
        }
        return;
    }
    if (v->ak47_mesh != NULL) {
        Sw3dTarget target;
        sw3d_target_init(&target, v->pixels, v->depth_buffer, cam->width, cam->height);
        Sw3dCamera sc;
        sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
        Vec3 light = vec3_normalize(vec3_create(FPS_VIEW_MESH_LIGHT_X, FPS_VIEW_MESH_LIGHT_Y, FPS_VIEW_MESH_LIGHT_Z));

        float yr = cam->yaw_degrees * FPS_VIEW_DEG_TO_RAD;
        float pr = cam->pitch_degrees * FPS_VIEW_DEG_TO_RAD;
        float fx = sinf(yr) * cosf(pr), fy = -sinf(pr), fz = cosf(yr) * cosf(pr);
        float rx = cosf(yr), rz = -sinf(yr);
        Vec3 wpn_pos = cam->position;
        wpn_pos.x += fx * FPS_VIEW_MESH_WPN_FWD + rx * FPS_VIEW_MESH_WPN_RIGHT;
        wpn_pos.y += fy * FPS_VIEW_MESH_WPN_FWD - FPS_VIEW_MESH_WPN_DOWN;
        wpn_pos.z += fz * FPS_VIEW_MESH_WPN_FWD + rz * FPS_VIEW_MESH_WPN_RIGHT;
        Vec3 w_scale = {FPS_VIEW_MESH_SCALE_AK47, FPS_VIEW_MESH_SCALE_AK47, FPS_VIEW_MESH_SCALE_AK47};
        fps_view_mesh_draw(&target, &sc, v->ak47_mesh, wpn_pos, cam->yaw_degrees - FPS_VIEW_MESH_WPN_YAW_OFFSET, cam->pitch_degrees, w_scale, FPS_VIEW_MESH_COLOR_AK47, light);
        return;
    }
    int32_t gx = (int32_t)v->width - FPS_VIEW_VM_OFFSET_X;
    int32_t gy = (int32_t)v->height - FPS_VIEW_VM_OFFSET_Y;
    float bob = sinf(v->elapsed_time * FPS_VIEW_VM_BOB_FREQ) * (game->player.is_moving ? FPS_VIEW_VM_BOB_MOVE : FPS_VIEW_VM_BOB_IDLE);
    gy += (int32_t)bob;
    for (int32_t y = gy; y < gy + FPS_VIEW_VM_H && y < (int32_t)v->height; y++) {
        if (y < I32_ZERO) { continue; }
        uint32_t row = (uint32_t)y * v->width;
        for (int32_t x = gx; x < gx + FPS_VIEW_VM_W && x < (int32_t)v->width; x++) {
            if (x < I32_ZERO) { continue; }
            v->pixels[row + (uint32_t)x] = FPS_VIEW_COLOR_WALL_BASE;
        }
    }
}

EngineResult fps_view_update(FpsView *view, const FpsRenderSnapshot *game, float delta_seconds)
{
    if (view == NULL || game == NULL || !isfinite(delta_seconds) || delta_seconds < FPS_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->elapsed_time += delta_seconds;
    if (game->kill_count > view->prev_kills) {
        view->hit_flash_timer = FPS_VIEW_HIT_FLASH_DURATION;
        view->prev_kills = game->kill_count;
    } else if (view->hit_flash_timer > FPS_VIEW_F32_ZERO) {
        view->hit_flash_timer -= delta_seconds;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_view_render(FpsView *view, const FpsRenderSnapshot *game, PlatformWindow *window, float delta_seconds)
{
    (void)delta_seconds;
    if (view == NULL || game == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    float eye_h = game->player.current_eye_height;
    FpsViewCamera cam = {0};
    cam.position = game->player.position;
    cam.position.y += eye_h;
    cam.yaw_degrees = game->player.yaw_degrees;
    cam.pitch_degrees = game->player.pitch_degrees;
    cam.fov_degrees = FPS_VIEW_FOV_DEFAULT_DEG;
    cam.width = view->width;
    cam.height = view->height;
    cam.aspect_ratio = (float)view->width / (float)view->height;
    float half_fov_rad = cam.fov_degrees * FPS_VIEW_DEG_TO_RAD * FPS_VIEW_HALF_FACTOR;
    cam.focal_length = ((float)view->height * FPS_VIEW_HALF_FACTOR) / tanf(half_fov_rad);

    if (game->player.camera_mode == FPS_CAMERA_THIRD_PERSON) {
        float yr = cam.yaw_degrees * FPS_VIEW_DEG_TO_RAD;
        float pr = cam.pitch_degrees * FPS_VIEW_DEG_TO_RAD;
        float fwd_x = sinf(yr) * cosf(pr);
        float fwd_y = -sinf(pr);
        float fwd_z = cosf(yr) * cosf(pr);
        cam.position.x -= fwd_x * FPS_VIEW_TPS_DIST - cosf(yr) * FPS_VIEW_TPS_SHOULDER_OFF;
        cam.position.y -= fwd_y * FPS_VIEW_TPS_DIST - FPS_VIEW_TPS_HEIGHT_OFF;
        cam.position.z -= fwd_z * FPS_VIEW_TPS_DIST + sinf(yr) * FPS_VIEW_TPS_SHOULDER_OFF;
    }

    fps_view_raster_clear(view->pixels, view->depth_buffer, view->width, view->height, cam.pitch_degrees);
    render_hospital_rooms(view, &cam, &game->hospital);
    render_world_items(view, &cam, game);
    render_monsters(view, &cam, game);
    render_viewmodel(view, &cam, game);

    fps_view_hud_draw_crosshair(view->pixels, view->width, view->height, view->hit_flash_timer > FPS_VIEW_F32_ZERO);
    fps_view_hud_draw_tooltip(view->pixels, view->width, view->height, &game->tooltip);
    fps_view_hud_draw_status(view->pixels, view->width, view->height, &game->player, &game->weapons, game->score, game->kill_count, view->hud_texts);
    fps_view_hud_draw_banner(view->pixels, view->width, view->height, game->is_victory, game->is_game_over, view->hud_texts);
    if (game->is_paused) {
        fps_view_hud_draw_pause_menu(view->pixels, view->width, view->height, view->hud_texts);
    }

    if (window != NULL) {
        return platform_window_present_framebuffer(window, view->pixels, view->width, view->height);
    }
    return ENGINE_RESULT_OK;
}
