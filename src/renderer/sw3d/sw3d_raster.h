#ifndef RENDERER_SW3D_SW3D_RASTER_H
#define RENDERER_SW3D_SW3D_RASTER_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "math/vec3.h"
#include "renderer/sw3d/sw3d_clip.h"
#include "renderer/sw3d/sw3d_target.h"
uint32_t sw3d_raster_shade_color(uint32_t base_color, float light_factor, float depth);

void sw3d_raster_draw_triangle(
    Sw3dTarget *target,
    const Sw3dVertex *v0,
    const Sw3dVertex *v1,
    const Sw3dVertex *v2,
    uint32_t color);

void sw3d_raster_draw_polygon_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    const Vec3 *world_verts,
    uint32_t vert_count,
    uint32_t color,
    Vec3 normal,
    Vec3 light_dir);

void sw3d_raster_draw_box_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    Vec3 center,
    Vec3 size,
    uint32_t color,
    Vec3 light_dir);

void sw3d_raster_draw_shadow_3d(
    Sw3dTarget *target,
    const Sw3dCamera *cam,
    Vec3 center,
    float rad_x,
    float rad_z);

#endif
