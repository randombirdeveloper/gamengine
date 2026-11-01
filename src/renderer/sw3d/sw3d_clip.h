#ifndef RENDERER_SW3D_SW3D_CLIP_H
#define RENDERER_SW3D_SW3D_CLIP_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "math/vec3.h"
#include "renderer/sw3d/sw3d_defs.h"

typedef struct Sw3dVertex {
    Vec3 pos;
    float inv_z;
    float sx;
    float sy;
} Sw3dVertex;

typedef struct Sw3dCamera {
    Vec3 position;
    float yaw_degrees;
    float pitch_degrees;
    float fov_degrees;
    float focal_length;
    uint32_t width;
    uint32_t height;
} Sw3dCamera;

void sw3d_camera_init(
    Sw3dCamera *cam,
    Vec3 position,
    float yaw_degrees,
    float pitch_degrees,
    float fov_degrees,
    uint32_t width,
    uint32_t height);

ENGINE_NODISCARD Vec3 sw3d_camera_transform_point(
    const Sw3dCamera *cam,
    Vec3 world_pos);

ENGINE_NODISCARD bool sw3d_camera_project_point(
    const Sw3dCamera *cam,
    Vec3 cam_space_pos,
    Sw3dVertex *out_vert);

void sw3d_clip_triangle_near_plane(
    const Vec3 in_pts[SW3D_VERT_PER_TRI],
    float near_z,
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI],
    uint32_t *out_count);

#endif
