#include "game/fps_decal_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"

bool fps_decal_clip_footprint(AABB3 local_bounds, Vec3 local_pos, Vec3 local_norm, float *in_out_size)
{
    if (in_out_size == NULL) { return false; }
    float abs_x = fabsf(local_norm.x);
    float abs_y = fabsf(local_norm.y);
    float abs_z = fabsf(local_norm.z);
    float u_min = FPS_F32_ZERO, u_max = FPS_F32_ZERO;
    float v_min = FPS_F32_ZERO, v_max = FPS_F32_ZERO;
    float u = FPS_F32_ZERO, v = FPS_F32_ZERO;
    if (abs_x >= abs_y && abs_x >= abs_z) {
        u_min = local_bounds.min.y; u_max = local_bounds.max.y; u = local_pos.y;
        v_min = local_bounds.min.z; v_max = local_bounds.max.z; v = local_pos.z;
    } else if (abs_y >= abs_x && abs_y >= abs_z) {
        u_min = local_bounds.min.x; u_max = local_bounds.max.x; u = local_pos.x;
        v_min = local_bounds.min.z; v_max = local_bounds.max.z; v = local_pos.z;
    } else {
        u_min = local_bounds.min.x; u_max = local_bounds.max.x; u = local_pos.x;
        v_min = local_bounds.min.y; v_max = local_bounds.max.y; v = local_pos.y;
    }
    if (u < u_min || u > u_max || v < v_min || v > v_max) { return false; }
    float c_u = fminf(u - u_min, u_max - u);
    float c_v = fminf(v - v_min, v_max - v);
    if (c_u <= FPS_F32_ZERO || c_v <= FPS_F32_ZERO) { return false; }
    float max_r = fminf(c_u, c_v);
    float half_s = *in_out_size * FPS_DECAL_GEOM_HALF_FACTOR;
    if (half_s > max_r) {
        float clipped = max_r * FPS_DECAL_GEOM_DOUBLE_FACTOR;
        if (clipped < FPS_DECAL_GEOM_MIN_SIZE) { return false; }
        *in_out_size = clipped;
    }
    return true;
}

Vec3 fps_decal_transform_normal_world_to_local(Mat4 world_transform, Vec3 world_norm)
{
    Mat4 trans = mat4_transpose(world_transform);
    return vec3_normalize(mat4_transform_vec3_dir(trans, world_norm));
}

Vec3 fps_decal_transform_normal_local_to_world(Mat4 world_transform, Vec3 local_norm)
{
    Mat4 inv = {0};
    if (mat4_inverse(world_transform, &inv)) {
        Mat4 inv_t = mat4_transpose(inv);
        return vec3_normalize(mat4_transform_vec3_dir(inv_t, local_norm));
    }
    return vec3_normalize(mat4_transform_vec3_dir(world_transform, local_norm));
}

void fps_decal_build_tangent_frame(Vec3 local_norm, Vec3 *out_tangent, Vec3 *out_bitangent)
{
    Vec3 helper = fabsf(local_norm.y) > FPS_DECAL_GEOM_UP_THRESHOLD ?
        vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO) : vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    Vec3 tangent = vec3_normalize(vec3_cross(helper, local_norm));
    if (out_tangent != NULL) { *out_tangent = tangent; }
    if (out_bitangent != NULL) { *out_bitangent = vec3_cross(local_norm, tangent); }
}
