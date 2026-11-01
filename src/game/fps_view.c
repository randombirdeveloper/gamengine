#include "game/fps_view.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_view_hud.h"
#include "game/fps_view_raster.h"
#include "memory/memory_defs.h"

struct FpsView {
    Allocator *allocator;
    uint32_t width;
    uint32_t height;
    uint32_t *pixels;
    float *depth_buffer;
    float elapsed_time;
    float hit_flash_timer;
    uint32_t prev_kills;
};

EngineResult fps_view_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    FpsView **out_view)
{
    if (allocator == NULL || out_view == NULL || width == U32_ZERO || height == U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_view = NULL;
    FpsView *view = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(FpsView), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&view);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    view->allocator = allocator;
    view->width = width;
    view->height = height;

    size_t pixel_bytes = (size_t)width * (size_t)height * sizeof(uint32_t);
    res = allocator_alloc_zeroed(allocator, pixel_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&view->pixels);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, view, sizeof(FpsView)));
        return res;
    }
    size_t depth_bytes = (size_t)width * (size_t)height * sizeof(float);
    res = allocator_alloc_zeroed(allocator, depth_bytes, MEMORY_PTR_ALIGNMENT_BYTES, (void **)&view->depth_buffer);
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, view->pixels, pixel_bytes));
        engine_result_ignore(allocator_free(allocator, view, sizeof(FpsView)));
        return res;
    }
    *out_view = view;
    return ENGINE_RESULT_OK;
}

EngineResult fps_view_destroy(FpsView *view)
{
    if (view == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *allocator = view->allocator;
    size_t pixel_bytes = (size_t)view->width * (size_t)view->height * sizeof(uint32_t);
    size_t depth_bytes = (size_t)view->width * (size_t)view->height * sizeof(float);
    if (view->pixels != NULL) {
        engine_result_ignore(allocator_free(allocator, view->pixels, pixel_bytes));
    }
    if (view->depth_buffer != NULL) {
        engine_result_ignore(allocator_free(allocator, view->depth_buffer, depth_bytes));
    }
    return allocator_free(allocator, view, sizeof(FpsView));
}

static void render_hospital_rooms(FpsView *v, const FpsViewCamera *cam, const FpsHospital *hosp)
{
    for (uint32_t r = U32_ZERO; r < FPS_HOSPITAL_ROOM_COUNT; r += U32_ONE) {
        const FpsHospitalRoom *room = &hosp->rooms[r];
        Vec3 flr_center = room->center;
        flr_center.y = FPS_VIEW_F32_ZERO;
        Vec3 flr_size = {room->extents.x * FPS_VIEW_F32_TWO, FPS_VIEW_ROOM_FLR_THICK, room->extents.z * FPS_VIEW_F32_TWO};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, flr_center, flr_size, FPS_VIEW_COLOR_FLOOR_A);

        Vec3 ceil_center = room->center;
        ceil_center.y = FPS_VIEW_ROOM_WALL_H;
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, ceil_center, flr_size, FPS_VIEW_COLOR_SKY_BOTTOM);

        Vec3 w_north = {room->center.x, FPS_VIEW_ROOM_WALL_HALF_H, room->center.z + room->extents.z};
        Vec3 s_north = {room->extents.x * FPS_VIEW_F32_TWO, FPS_VIEW_ROOM_WALL_H, FPS_VIEW_ROOM_WALL_THICK};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, w_north, s_north, FPS_VIEW_COLOR_WALL_BASE);

        Vec3 w_south = {room->center.x, FPS_VIEW_ROOM_WALL_HALF_H, room->center.z - room->extents.z};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, w_south, s_north, FPS_VIEW_COLOR_WALL_BASE);

        Vec3 w_west = {room->center.x - room->extents.x, FPS_VIEW_ROOM_WALL_HALF_H, room->center.z};
        Vec3 s_west = {FPS_VIEW_ROOM_WALL_THICK, FPS_VIEW_ROOM_WALL_H, room->extents.z * FPS_VIEW_F32_TWO};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, w_west, s_west, FPS_VIEW_COLOR_WALL_ACCENT);

        Vec3 w_east = {room->center.x + room->extents.x, FPS_VIEW_ROOM_WALL_HALF_H, room->center.z};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, w_east, s_west, FPS_VIEW_COLOR_WALL_ACCENT);
    }
    for (uint32_t d = U32_ZERO; d < FPS_HOSPITAL_DOOR_COUNT; d += U32_ONE) {
        const FpsHospitalDoor *door = &hosp->doors[d];
        Vec3 door_sz = {FPS_VIEW_DOOR_SZ_X, FPS_VIEW_DOOR_SZ_Y, FPS_VIEW_DOOR_SZ_Z};
        Vec3 door_pos = door->position;
        door_pos.y = FPS_VIEW_DOOR_POS_Y;
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, door_pos, door_sz, FPS_VIEW_COLOR_DOOR);
    }
}

static void render_monsters(FpsView *v, const FpsViewCamera *cam, const FpsGame *game)
{
    for (uint32_t m = U32_ZERO; m < game->monster_count; m += U32_ONE) {
        const FpsMonster *mon = &game->monsters[m];
        if (!mon->is_active) {
            continue;
        }
        fps_view_raster_draw_shadow(v->pixels, v->depth_buffer, cam, mon->position, FPS_VIEW_SHADOW_RAD_X, FPS_VIEW_SHADOW_RAD_Z);

        uint32_t body_col = (mon->monster_kind == FPS_MONSTER_TANK) ? FPS_VIEW_COLOR_TANK_BODY : ((mon->monster_kind == FPS_MONSTER_CRAWLER) ? FPS_VIEW_COLOR_CRAWLER_BODY : FPS_VIEW_COLOR_ZOMBIE_BODY);
        Vec3 b_sz = (mon->monster_kind == FPS_MONSTER_TANK) ? (Vec3){FPS_VIEW_TANK_SZ_X, FPS_VIEW_TANK_SZ_Y, FPS_VIEW_TANK_SZ_Z} : ((mon->monster_kind == FPS_MONSTER_CRAWLER) ? (Vec3){FPS_VIEW_CRAWLER_SZ_X, FPS_VIEW_CRAWLER_SZ_Y, FPS_VIEW_CRAWLER_SZ_Z} : (Vec3){FPS_VIEW_ZOMBIE_SZ_X, FPS_VIEW_ZOMBIE_SZ_Y, FPS_VIEW_ZOMBIE_SZ_Z});
        Vec3 b_pos = mon->position;
        b_pos.y += b_sz.y * FPS_VIEW_HALF_FACTOR;
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, b_pos, b_sz, body_col);

        Vec3 h_pos = mon->position;
        h_pos.y += b_sz.y + FPS_VIEW_HEAD_OFFSET_Y;
        Vec3 h_sz = {FPS_VIEW_HEAD_SZ, FPS_VIEW_HEAD_SZ, FPS_VIEW_HEAD_SZ};
        fps_view_raster_draw_box(v->pixels, v->depth_buffer, cam, h_pos, h_sz, FPS_VIEW_COLOR_ZOMBIE_HEAD);

        fps_view_hud_draw_enemy_health(v->pixels, v->depth_buffer, cam, mon->position, mon->health, mon->max_health);
    }
}

static void render_viewmodel(FpsView *v, const FpsGame *game)
{
    if (game->player.camera_mode == FPS_CAMERA_THIRD_PERSON) {
        return;
    }
    int32_t gx = (int32_t)v->width - FPS_VIEW_VM_OFFSET_X;
    int32_t gy = (int32_t)v->height - FPS_VIEW_VM_OFFSET_Y;
    float bob = sinf(v->elapsed_time * FPS_VIEW_VM_BOB_FREQ) * (game->player.is_moving ? FPS_VIEW_VM_BOB_MOVE : FPS_VIEW_VM_BOB_IDLE);
    gy += (int32_t)bob;

    for (int32_t y = gy; y < gy + FPS_VIEW_VM_H && y < (int32_t)v->height; y++) {
        uint32_t row = (uint32_t)y * v->width;
        for (int32_t x = gx; x < gx + FPS_VIEW_VM_W && x < (int32_t)v->width; x++) {
            int32_t lx = x - gx, ly = y - gy;
            if (lx >= FPS_VIEW_VM_BARREL_X0 && lx <= FPS_VIEW_VM_BARREL_X1 && ly >= FPS_VIEW_VM_BARREL_Y0 && ly <= FPS_VIEW_VM_BARREL_Y1) {
                v->pixels[row + (uint32_t)x] = FPS_VIEW_COLOR_FLOOR_B;
            } else if (lx >= FPS_VIEW_VM_BODY_X0 && lx <= FPS_VIEW_VM_BODY_X1 && ly >= FPS_VIEW_VM_BODY_Y0 && ly <= FPS_VIEW_VM_BODY_Y1) {
                v->pixels[row + (uint32_t)x] = FPS_VIEW_COLOR_WALL_BASE;
            } else if (lx >= FPS_VIEW_VM_GRIP_X0 && lx <= FPS_VIEW_VM_GRIP_X1 && ly >= FPS_VIEW_VM_GRIP_Y0 && ly <= FPS_VIEW_VM_GRIP_Y1) {
                v->pixels[row + (uint32_t)x] = FPS_VIEW_COLOR_FLOOR_A;
            }
        }
    }
}

EngineResult fps_view_render(
    FpsView *view,
    const FpsGame *game,
    PlatformWindow *window,
    float delta_seconds)
{
    if (view == NULL || game == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->elapsed_time += delta_seconds;
    if (game->kill_count > view->prev_kills) {
        view->hit_flash_timer = FPS_VIEW_HIT_FLASH_DURATION;
        view->prev_kills = game->kill_count;
    } else if (view->hit_flash_timer > FPS_VIEW_F32_ZERO) {
        view->hit_flash_timer -= delta_seconds;
    }

    float eye_h = (game->player.stance == FPS_STANCE_CROUCH) ? FPS_VIEW_EYE_CROUCH : ((game->player.stance == FPS_STANCE_PRONE) ? FPS_VIEW_EYE_PRONE : ((game->player.stance == FPS_STANCE_SNEAK) ? FPS_VIEW_EYE_SNEAK : FPS_VIEW_EYE_STAND));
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
    render_monsters(view, &cam, game);
    render_viewmodel(view, game);

    fps_view_hud_draw_crosshair(view->pixels, view->width, view->height, view->hit_flash_timer > FPS_VIEW_F32_ZERO);
    fps_view_hud_draw_status(view->pixels, view->width, view->height, &game->player, &game->weapons, game->score, game->kill_count);
    fps_view_hud_draw_banner(view->pixels, view->width, view->height, game->is_victory, game->is_game_over);

    if (window != NULL) {
        return platform_window_present_framebuffer(window, view->pixels, view->width, view->height);
    }
    return ENGINE_RESULT_OK;
}

const uint32_t *fps_view_get_pixel_buffer(const FpsView *view) { return (view != NULL) ? view->pixels : NULL; }
uint32_t *fps_view_get_pixels_mut(FpsView *view) { return (view != NULL) ? view->pixels : NULL; }
uint32_t fps_view_get_width(const FpsView *view) { return (view != NULL) ? view->width : U32_ZERO; }
uint32_t fps_view_get_height(const FpsView *view) { return (view != NULL) ? view->height : U32_ZERO; }