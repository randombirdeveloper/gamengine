#ifndef GAME_FPS_VIEW_RASTER_H
#define GAME_FPS_VIEW_RASTER_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_view_defs.h"
#include "math/vec3.h"

typedef struct FpsViewCamera {
    Vec3 position;
    float yaw_degrees;
    float pitch_degrees;
    float fov_degrees;
    float aspect_ratio;
    float focal_length;
    uint32_t width;
    uint32_t height;
} FpsViewCamera;

typedef struct FpsViewProjVertex {
    float sx;
    float sy;
    float sz;
    bool valid;
} FpsViewProjVertex;

void fps_view_raster_clear(
    uint32_t *pixels,
    float *depth_buffer,
    uint32_t width,
    uint32_t height,
    float pitch_degrees);

FpsViewProjVertex fps_view_raster_project(
    const FpsViewCamera *cam,
    Vec3 world_pos);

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
    float normal_dot_light);

void fps_view_raster_draw_box(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 center,
    Vec3 size,
    uint32_t color);

void fps_view_raster_draw_shadow(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 center,
    float rad_x,
    float rad_z);

#endif