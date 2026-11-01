#include "game/fps_view_raster.h"
#include <math.h>
#include "core/core_defs.h"
#include "renderer/sw3d/sw3d_clip.h"
#include "renderer/sw3d/sw3d_defs.h"
#include "renderer/sw3d/sw3d_raster.h"
#include "renderer/sw3d/sw3d_target.h"

void fps_view_raster_clear(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    float pitch_degrees)
{
    if (pixels == NULL || depth_buffer == NULL || width == U32_ZERO || height == U32_ZERO) {
        return;
    }
    Sw3dTarget target;
    sw3d_target_init(&target, pixels, depth_buffer, width, height);
    float horizon_y = (float)height * FPS_VIEW_HALF_FACTOR + pitch_degrees * FPS_VIEW_HORIZON_FACTOR;
    sw3d_target_clear(&target, horizon_y, FPS_VIEW_COLOR_SKY_TOP, FPS_VIEW_COLOR_SKY_BOTTOM, FPS_VIEW_COLOR_FLOOR_A);
}

FpsViewProjVertex fps_view_raster_project(
    const FpsViewCamera *cam,
    Vec3 world_pos)
{
    FpsViewProjVertex res = {FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, FPS_VIEW_F32_ZERO, false};
    if (cam == NULL || cam->width == U32_ZERO || cam->height == U32_ZERO) {
        return res;
    }
    Sw3dCamera sc;
    sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
    Vec3 cp = sw3d_camera_transform_point(&sc, world_pos);
    if (cp.z <= SW3D_NEAR_PLANE) {
        return res;
    }
    Sw3dVertex sv;
    if (sw3d_camera_project_point(&sc, cp, &sv)) {
        res.sx = sv.sx;
        res.sy = sv.sy;
        res.sz = cp.z;
        res.valid = true;
    }
    return res;
}

void fps_view_raster_draw_quad_depth(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    const FpsViewProjVertex *v0,
    const FpsViewProjVertex *v1,
    const FpsViewProjVertex *v2,
    const FpsViewProjVertex *v3,
    uint32_t color,
    float normal_dot_light)
{
    if (pixels == NULL || depth_buffer == NULL || v0 == NULL || v1 == NULL || v2 == NULL || v3 == NULL) {
        return;
    }
    if (!v0->valid || !v1->valid || !v2->valid || !v3->valid) {
        return;
    }
    (void)width;
    (void)height;
    (void)color;
    (void)normal_dot_light;
}

void fps_view_raster_draw_box(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 center,
    Vec3 size,
    uint32_t color)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL || cam->width == U32_ZERO || cam->height == U32_ZERO) {
        return;
    }
    Sw3dTarget target;
    sw3d_target_init(&target, pixels, depth_buffer, cam->width, cam->height);
    Sw3dCamera sc;
    sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
    Vec3 light = vec3_normalize(vec3_create(FPS_VIEW_LIGHT_DIR_X, FPS_VIEW_LIGHT_DIR_Y, FPS_VIEW_LIGHT_DIR_Z));
    sw3d_raster_draw_box_3d(&target, &sc, center, size, color, light);
}

void fps_view_raster_draw_shadow(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 ground_pos,
    float rad_x,
    float rad_z)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL || cam->width == U32_ZERO || cam->height == U32_ZERO) {
        return;
    }
    Sw3dTarget target;
    sw3d_target_init(&target, pixels, depth_buffer, cam->width, cam->height);
    Sw3dCamera sc;
    sw3d_camera_init(&sc, cam->position, cam->yaw_degrees, cam->pitch_degrees, cam->fov_degrees, cam->width, cam->height);
    sw3d_raster_draw_shadow_3d(&target, &sc, ground_pos, rad_x, rad_z);
}
