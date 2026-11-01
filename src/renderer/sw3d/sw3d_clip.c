#include "renderer/sw3d/sw3d_clip.h"
#include <math.h>
#include "core/core_defs.h"

void sw3d_camera_init(
    Sw3dCamera *cam,
    Vec3 position,
    float yaw_degrees,
    float pitch_degrees,
    float fov_degrees,
    uint32_t width,
    uint32_t height)
{
    if (cam == NULL) {
        return;
    }
    cam->position = position;
    cam->yaw_degrees = yaw_degrees;
    cam->pitch_degrees = pitch_degrees;
    cam->fov_degrees = fov_degrees;
    cam->width = width;
    cam->height = height;
    float fov_rad = fov_degrees * SW3D_DEG_TO_RAD;
    float half_fov = fov_rad * SW3D_HALF_FACTOR;
    float tan_half = tanf(half_fov);
    cam->focal_length = (tan_half > SW3D_F32_EPSILON) ? (((float)height * SW3D_HALF_FACTOR) / tan_half) : ((float)height * SW3D_HALF_FACTOR);
}

Vec3 sw3d_camera_transform_point(
    const Sw3dCamera *cam,
    Vec3 world_pos)
{
    if (cam == NULL) {
        return world_pos;
    }
    float dx = world_pos.x - cam->position.x;
    float dy = world_pos.y - cam->position.y;
    float dz = world_pos.z - cam->position.z;

    float yaw_rad = cam->yaw_degrees * SW3D_DEG_TO_RAD;
    float cos_y = cosf(yaw_rad);
    float sin_y = sinf(yaw_rad);
    float x1 = dx * cos_y - dz * sin_y;
    float z1 = dx * sin_y + dz * cos_y;

    float pitch_rad = cam->pitch_degrees * SW3D_DEG_TO_RAD;
    float cos_p = cosf(pitch_rad);
    float sin_p = sinf(pitch_rad);
    float y2 = dy * cos_p - z1 * sin_p;
    float z2 = dy * sin_p + z1 * cos_p;

    return vec3_create(x1, y2, z2);
}

bool sw3d_camera_project_point(
    const Sw3dCamera *cam,
    Vec3 cam_space_pos,
    Sw3dVertex *out_vert)
{
    if (cam == NULL || out_vert == NULL || cam_space_pos.z < SW3D_NEAR_PLANE) {
        return false;
    }
    float inv_z = SW3D_F32_ONE / cam_space_pos.z;
    out_vert->pos = cam_space_pos;
    out_vert->inv_z = inv_z;
    out_vert->sx = ((float)cam->width * SW3D_HALF_FACTOR) + (cam_space_pos.x * inv_z * cam->focal_length);
    out_vert->sy = ((float)cam->height * SW3D_HALF_FACTOR) - (cam_space_pos.y * inv_z * cam->focal_length);
    return true;
}

static Vec3 clip_edge(Vec3 p_in, Vec3 p_out, float near_z)
{
    float denom = p_out.z - p_in.z;
    float t = (fabsf(denom) > SW3D_F32_EPSILON) ? (near_z - p_in.z) / denom : SW3D_F32_ZERO;
    t = (t < SW3D_F32_ZERO) ? SW3D_F32_ZERO : ((t > SW3D_F32_ONE) ? SW3D_F32_ONE : t);
    Vec3 res;
    res.x = p_in.x + t * (p_out.x - p_in.x);
    res.y = p_in.y + t * (p_out.y - p_in.y);
    res.z = near_z;
    return res;
}

void sw3d_clip_triangle_near_plane(
    const Vec3 in_pts[SW3D_VERT_PER_TRI],
    float near_z,
    Vec3 out_tris[SW3D_MAX_CLIPPED_TRIS][SW3D_VERT_PER_TRI],
    uint32_t *out_count)
{
    if (in_pts == NULL || out_tris == NULL || out_count == NULL) {
        return;
    }
    *out_count = U32_ZERO;
    bool is_in[SW3D_VERT_PER_TRI] = {
        in_pts[SW3D_INDEX_0].z >= near_z,
        in_pts[SW3D_INDEX_1].z >= near_z,
        in_pts[SW3D_INDEX_2].z >= near_z
    };
    uint32_t in_count = (is_in[SW3D_INDEX_0] ? U32_ONE : U32_ZERO) +
                        (is_in[SW3D_INDEX_1] ? U32_ONE : U32_ZERO) +
                        (is_in[SW3D_INDEX_2] ? U32_ONE : U32_ZERO);

    if (in_count == SW3D_VERT_PER_TRI) {
        out_tris[SW3D_INDEX_0][SW3D_INDEX_0] = in_pts[SW3D_INDEX_0];
        out_tris[SW3D_INDEX_0][SW3D_INDEX_1] = in_pts[SW3D_INDEX_1];
        out_tris[SW3D_INDEX_0][SW3D_INDEX_2] = in_pts[SW3D_INDEX_2];
        *out_count = U32_ONE;
    } else if (in_count == U32_ONE) {
        uint32_t i0 = is_in[SW3D_INDEX_0] ? SW3D_INDEX_0 : (is_in[SW3D_INDEX_1] ? SW3D_INDEX_1 : SW3D_INDEX_2);
        uint32_t i1 = (i0 + U32_ONE) % SW3D_VERT_PER_TRI;
        uint32_t i2 = (i0 + SW3D_MAX_CLIPPED_TRIS) % SW3D_VERT_PER_TRI;
        Vec3 c1 = clip_edge(in_pts[i0], in_pts[i1], near_z);
        Vec3 c2 = clip_edge(in_pts[i0], in_pts[i2], near_z);
        out_tris[SW3D_INDEX_0][SW3D_INDEX_0] = in_pts[i0];
        out_tris[SW3D_INDEX_0][SW3D_INDEX_1] = c1;
        out_tris[SW3D_INDEX_0][SW3D_INDEX_2] = c2;
        *out_count = U32_ONE;
    } else if (in_count == SW3D_MAX_CLIPPED_TRIS) {
        uint32_t i_out = (!is_in[SW3D_INDEX_0]) ? SW3D_INDEX_0 : ((!is_in[SW3D_INDEX_1]) ? SW3D_INDEX_1 : SW3D_INDEX_2);
        uint32_t i_in1 = (i_out + U32_ONE) % SW3D_VERT_PER_TRI;
        uint32_t i_in2 = (i_out + SW3D_MAX_CLIPPED_TRIS) % SW3D_VERT_PER_TRI;
        Vec3 c1 = clip_edge(in_pts[i_in1], in_pts[i_out], near_z);
        Vec3 c2 = clip_edge(in_pts[i_in2], in_pts[i_out], near_z);
        out_tris[SW3D_INDEX_0][SW3D_INDEX_0] = in_pts[i_in1];
        out_tris[SW3D_INDEX_0][SW3D_INDEX_1] = in_pts[i_in2];
        out_tris[SW3D_INDEX_0][SW3D_INDEX_2] = c2;
        out_tris[SW3D_INDEX_1][SW3D_INDEX_0] = in_pts[i_in1];
        out_tris[SW3D_INDEX_1][SW3D_INDEX_1] = c2;
        out_tris[SW3D_INDEX_1][SW3D_INDEX_2] = c1;
        *out_count = SW3D_MAX_CLIPPED_TRIS;
    }
}
