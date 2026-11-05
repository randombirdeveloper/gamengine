#include "game/fps_decal_geometry.h"
#include <math.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"

typedef struct FpsDecalClipPlane {
    Vec3 normal;
    float offset;
} FpsDecalClipPlane;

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

void fps_decal_build_unclipped_quad(
    Vec3 center, Vec3 t_half, Vec3 b_half, FpsDecalClippedPolygon *out_poly)
{
    if (out_poly == NULL) { return; }
    out_poly->vertices[FPS_DECAL_QUAD_IDX_0] = vec3_sub(vec3_sub(center, t_half), b_half);
    out_poly->vertices[FPS_DECAL_QUAD_IDX_1] = vec3_sub(vec3_add(center, t_half), b_half);
    out_poly->vertices[FPS_DECAL_QUAD_IDX_2] = vec3_add(vec3_add(center, t_half), b_half);
    out_poly->vertices[FPS_DECAL_QUAD_IDX_3] = vec3_add(vec3_sub(center, t_half), b_half);
    out_poly->uvs[FPS_DECAL_QUAD_IDX_0] = vec2_create(FPS_F32_ZERO, FPS_F32_ZERO);
    out_poly->uvs[FPS_DECAL_QUAD_IDX_1] = vec2_create(FPS_F32_ONE, FPS_F32_ZERO);
    out_poly->uvs[FPS_DECAL_QUAD_IDX_2] = vec2_create(FPS_F32_ONE, FPS_F32_ONE);
    out_poly->uvs[FPS_DECAL_QUAD_IDX_3] = vec2_create(FPS_F32_ZERO, FPS_F32_ONE);
    out_poly->vertex_count = FPS_DECAL_QUAD_VERTS;
}

static void clip_polygon_against_plane(
    const FpsDecalClippedPolygon *in_poly,
    FpsDecalClipPlane plane,
    FpsDecalClippedPolygon *out_poly)
{
    out_poly->vertex_count = U32_ZERO;
    if (in_poly->vertex_count < FPS_DECAL_MIN_CLIP_VERTS) { return; }
    for (uint32_t i = U32_ZERO; i < in_poly->vertex_count; i += U32_ONE) {
        uint32_t prev_idx = (i + in_poly->vertex_count - U32_ONE) % in_poly->vertex_count;
        Vec3 curr_v = in_poly->vertices[i];
        Vec3 prev_v = in_poly->vertices[prev_idx];
        Vec2 curr_uv = in_poly->uvs[i];
        Vec2 prev_uv = in_poly->uvs[prev_idx];
        float curr_d = vec3_dot(plane.normal, curr_v) + plane.offset;
        float prev_d = vec3_dot(plane.normal, prev_v) + plane.offset;
        bool curr_in = curr_d >= -FPS_DECAL_GEOM_CLIP_EPSILON;
        bool prev_in = prev_d >= -FPS_DECAL_GEOM_CLIP_EPSILON;
        if (curr_in != prev_in && out_poly->vertex_count < FPS_DECAL_MAX_CLIP_VERTS) {
            float denom = prev_d - curr_d;
            float t = fabsf(denom) > FPS_DECAL_GEOM_CLIP_EPSILON ? (prev_d / denom) : FPS_DECAL_GEOM_HALF_FACTOR;
            if (t < FPS_F32_ZERO) { t = FPS_F32_ZERO; }
            if (t > FPS_F32_ONE) { t = FPS_F32_ONE; }
            out_poly->vertices[out_poly->vertex_count] = vec3_lerp(prev_v, curr_v, t);
            out_poly->uvs[out_poly->vertex_count] = vec2_lerp(prev_uv, curr_uv, t);
            out_poly->vertex_count += U32_ONE;
        }
        if (curr_in && out_poly->vertex_count < FPS_DECAL_MAX_CLIP_VERTS) {
            out_poly->vertices[out_poly->vertex_count] = curr_v;
            out_poly->uvs[out_poly->vertex_count] = curr_uv;
            out_poly->vertex_count += U32_ONE;
        }
    }
}

static bool clip_quad_against_planes(
    Vec3 center,
    Vec3 t_half,
    Vec3 b_half,
    const FpsDecalClipPlane *planes,
    uint32_t plane_count,
    FpsDecalClippedPolygon *out_poly)
{
    FpsDecalClippedPolygon current = {0};
    fps_decal_build_unclipped_quad(center, t_half, b_half, &current);
    for (uint32_t p = U32_ZERO; p < plane_count; p += U32_ONE) {
        FpsDecalClippedPolygon next = {0};
        clip_polygon_against_plane(&current, planes[p], &next);
        current = next;
        if (current.vertex_count < FPS_DECAL_MIN_CLIP_VERTS) { return false; }
    }
    float area_sum = FPS_F32_ZERO;
    Vec3 v0 = current.vertices[INDEX_FIRST];
    for (uint32_t i = U32_ONE; i + U32_ONE < current.vertex_count; i += U32_ONE) {
        Vec3 e1 = vec3_sub(current.vertices[i], v0);
        Vec3 e2 = vec3_sub(current.vertices[i + U32_ONE], v0);
        area_sum += vec3_length(vec3_cross(e1, e2));
    }
    if (area_sum < FPS_DECAL_GEOM_MIN_CLIP_AREA) { return false; }
    *out_poly = current;
    return true;
}

bool fps_decal_clip_polygon_to_bounds(
    AABB3 local_bounds, Vec3 local_pos, Vec3 local_norm,
    Vec3 local_t_half, Vec3 local_b_half, FpsDecalClippedPolygon *out_poly)
{
    if (out_poly == NULL) { return false; }
    out_poly->vertex_count = U32_ZERO;
    if (vec3_length_sq(local_norm) < FPS_DECAL_GEOM_MIN_NORM_SQ ||
        vec3_length_sq(local_t_half) < FPS_DECAL_GEOM_MIN_EXTENT_SQ ||
        vec3_length_sq(local_b_half) < FPS_DECAL_GEOM_MIN_EXTENT_SQ) {
        return false;
    }
    float abs_x = fabsf(local_norm.x);
    float abs_y = fabsf(local_norm.y);
    float abs_z = fabsf(local_norm.z);
    AABB3 clip_box = local_bounds;
    if (abs_x >= abs_y && abs_x >= abs_z) {
        if (local_pos.y < local_bounds.min.y - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.y > local_bounds.max.y + FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.z < local_bounds.min.z - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.z > local_bounds.max.z + FPS_DECAL_GEOM_FACE_EPSILON) { return false; }
        clip_box.min.x -= FPS_DECAL_GEOM_NORMAL_SLOP;
        clip_box.max.x += FPS_DECAL_GEOM_NORMAL_SLOP;
    } else if (abs_y >= abs_x && abs_y >= abs_z) {
        if (local_pos.x < local_bounds.min.x - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.x > local_bounds.max.x + FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.z < local_bounds.min.z - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.z > local_bounds.max.z + FPS_DECAL_GEOM_FACE_EPSILON) { return false; }
        clip_box.min.y -= FPS_DECAL_GEOM_NORMAL_SLOP;
        clip_box.max.y += FPS_DECAL_GEOM_NORMAL_SLOP;
    } else {
        if (local_pos.x < local_bounds.min.x - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.x > local_bounds.max.x + FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.y < local_bounds.min.y - FPS_DECAL_GEOM_FACE_EPSILON ||
            local_pos.y > local_bounds.max.y + FPS_DECAL_GEOM_FACE_EPSILON) { return false; }
        clip_box.min.z -= FPS_DECAL_GEOM_NORMAL_SLOP;
        clip_box.max.z += FPS_DECAL_GEOM_NORMAL_SLOP;
    }
    FpsDecalClipPlane planes[FPS_DECAL_BOX_PLANE_COUNT] = {
        {vec3_create(FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO), -clip_box.min.x},
        {vec3_create(-FPS_F32_ONE, FPS_F32_ZERO, FPS_F32_ZERO), clip_box.max.x},
        {vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO), -clip_box.min.y},
        {vec3_create(FPS_F32_ZERO, -FPS_F32_ONE, FPS_F32_ZERO), clip_box.max.y},
        {vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE), -clip_box.min.z},
        {vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, -FPS_F32_ONE), clip_box.max.z}
    };
    return clip_quad_against_planes(local_pos, local_t_half, local_b_half, planes, FPS_DECAL_BOX_PLANE_COUNT, out_poly);
}

bool fps_decal_clip_polygon_to_triangle(
    Vec3 tri_v0, Vec3 tri_v1, Vec3 tri_v2,
    Vec3 local_pos, Vec3 local_t_half, Vec3 local_b_half, FpsDecalClippedPolygon *out_poly)
{
    if (out_poly == NULL) { return false; }
    out_poly->vertex_count = U32_ZERO;
    Vec3 e0 = vec3_sub(tri_v1, tri_v0);
    Vec3 e1 = vec3_sub(tri_v2, tri_v1);
    Vec3 e2 = vec3_sub(tri_v0, tri_v2);
    Vec3 tri_cross = vec3_cross(e0, vec3_sub(tri_v2, tri_v0));
    if (vec3_length_sq(tri_cross) < FPS_DECAL_GEOM_MIN_NORM_SQ ||
        vec3_length_sq(local_t_half) < FPS_DECAL_GEOM_MIN_EXTENT_SQ ||
        vec3_length_sq(local_b_half) < FPS_DECAL_GEOM_MIN_EXTENT_SQ) {
        return false;
    }
    Vec3 tri_norm = vec3_normalize(tri_cross);
    Vec3 n0 = vec3_normalize(vec3_cross(tri_norm, e0));
    Vec3 n1 = vec3_normalize(vec3_cross(tri_norm, e1));
    Vec3 n2 = vec3_normalize(vec3_cross(tri_norm, e2));
    FpsDecalClipPlane planes[FPS_DECAL_TRI_EDGE_COUNT] = {
        {n0, -vec3_dot(n0, tri_v0)},
        {n1, -vec3_dot(n1, tri_v1)},
        {n2, -vec3_dot(n2, tri_v2)}
    };
    return clip_quad_against_planes(local_pos, local_t_half, local_b_half, planes, FPS_DECAL_TRI_EDGE_COUNT, out_poly);
}

AABB3 fps_decal_resolve_fridge_subbounds(AABB3 body_bounds, Vec3 local_pos, Vec3 local_norm)
{
    if (local_norm.z <= FPS_DECAL_GEOM_FRONT_NORM_THRESHOLD) { return body_bounds; }
    float width = body_bounds.max.x - body_bounds.min.x;
    float height = body_bounds.max.y - body_bounds.min.y;
    if (width <= FPS_F32_ZERO || height <= FPS_F32_ZERO) { return body_bounds; }
    float inner_half_x = width * FPS_DECAL_FRIDGE_INNER_HALF_X_RATIO;
    AABB3 sub = body_bounds;
    if (local_pos.x < -inner_half_x) { sub.max.x = -inner_half_x; return sub; }
    if (local_pos.x > inner_half_x) { sub.min.x = inner_half_x; return sub; }
    sub.min.x = -inner_half_x;
    sub.max.x = inner_half_x;
    static const float bands[FPS_DECAL_FRIDGE_BAND_COUNT][U32_TWO] = FPS_DECAL_FRIDGE_Y_BANDS;
    float norm_y = (local_pos.y - body_bounds.min.y) / height;
    for (uint32_t i = U32_ZERO; i < FPS_DECAL_FRIDGE_BAND_COUNT; i += U32_ONE) {
        if (norm_y >= bands[i][INDEX_FIRST] - FPS_DECAL_GEOM_FACE_EPSILON &&
            norm_y <= bands[i][U32_ONE] + FPS_DECAL_GEOM_FACE_EPSILON) {
            sub.min.y = body_bounds.min.y + bands[i][INDEX_FIRST] * height;
            sub.max.y = body_bounds.min.y + bands[i][U32_ONE] * height;
            break;
        }
    }
    return sub;
}

void fps_decal_transform_polygon_to_world(
    Mat4 world_transform, const Vec3 *local_vertices, uint32_t vertex_count, Vec3 *out_world_vertices)
{
    if (local_vertices == NULL || out_world_vertices == NULL) { return; }
    uint32_t count = vertex_count <= FPS_DECAL_MAX_CLIP_VERTS ? vertex_count : FPS_DECAL_MAX_CLIP_VERTS;
    for (uint32_t i = U32_ZERO; i < count; i += U32_ONE) {
        out_world_vertices[i] = mat4_transform_vec3(world_transform, local_vertices[i]);
    }
}

void fps_decal_transform_frame_to_world(
    Mat4 world_transform, Vec3 local_norm, Vec3 local_tangent,
    Vec3 *out_world_norm, Vec3 *out_world_tangent, Vec3 *out_world_bitangent)
{
    Vec3 wn = fps_decal_transform_normal_local_to_world(world_transform, local_norm);
    Vec3 raw_t = mat4_transform_vec3_dir(world_transform, local_tangent);
    Vec3 ortho_t = vec3_sub(raw_t, vec3_scale(wn, vec3_dot(wn, raw_t)));
    Vec3 wt = {0}, wb = {0};
    if (vec3_length_sq(ortho_t) > FPS_DECAL_GEOM_MIN_NORM_SQ) {
        wt = vec3_normalize(ortho_t);
        wb = vec3_normalize(vec3_cross(wn, wt));
    } else {
        fps_decal_build_tangent_frame(wn, &wt, &wb);
    }
    if (out_world_norm != NULL) { *out_world_norm = wn; }
    if (out_world_tangent != NULL) { *out_world_tangent = wt; }
    if (out_world_bitangent != NULL) { *out_world_bitangent = wb; }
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
