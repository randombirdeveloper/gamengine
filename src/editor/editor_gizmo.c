#include "editor/editor_gizmo.h"
#include <math.h>
#include <string.h>

static float gizmo_ray_segment_dist(
    Ray3 ray,
    Vec3 p0,
    Vec3 p1,
    float *out_ray_t)
{
    Vec3 u = ray.direction;
    Vec3 v = vec3_sub(p1, p0);
    Vec3 w = vec3_sub(ray.origin, p0);

    float a = vec3_dot(u, u);
    float b = vec3_dot(u, v);
    float c = vec3_dot(v, v);
    float d = vec3_dot(u, w);
    float e = vec3_dot(v, w);
    float denom = (a * c) - (b * b);

    float sc = EDITOR_F32_ZERO;
    float tc = EDITOR_F32_ZERO;

    if (denom < MATH_EPSILON_F32) {
        sc = EDITOR_F32_ZERO;
        tc = (b > c ? d / b : e / c);
    } else {
        sc = ((b * e) - (c * d)) / denom;
        tc = ((a * e) - (b * d)) / denom;
    }

    if (sc < EDITOR_F32_ZERO) {
        sc = EDITOR_F32_ZERO;
    }
    if (tc < EDITOR_F32_ZERO) {
        tc = EDITOR_F32_ZERO;
    } else if (tc > EDITOR_F32_ONE) {
        tc = EDITOR_F32_ONE;
    }

    Vec3 pt_ray = ray3_at(ray, sc);
    Vec3 pt_seg = vec3_add(p0, vec3_scale(v, tc));

    if (out_ray_t != NULL) {
        *out_ray_t = sc;
    }
    return vec3_distance(pt_ray, pt_seg);
}

EngineResult editor_gizmo_init(
    EditorGizmo *gizmo)
{
    if (gizmo == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(gizmo, (int)EDITOR_U32_ZERO, sizeof(EditorGizmo));
    gizmo->tool = EDITOR_TOOL_TRANSLATE;
    gizmo->mode = EDITOR_MODE_2D;
    gizmo->position = vec3_zero();
    gizmo->rotation = quat_identity();
    gizmo->scale = vec3_one();
    gizmo->active_axis = EDITOR_GIZMO_AXIS_NONE;
    gizmo->hovered_axis = EDITOR_GIZMO_AXIS_NONE;
    gizmo->handle_length = EDITOR_GIZMO_DEFAULT_LENGTH;
    gizmo->handle_radius = EDITOR_GIZMO_DEFAULT_RADIUS;
    return ENGINE_RESULT_OK;
}

EngineResult editor_gizmo_set_transform(
    EditorGizmo *gizmo,
    Vec3 position,
    Quat rotation,
    Vec3 scale)
{
    if (gizmo == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    gizmo->position = position;
    gizmo->rotation = rotation;
    gizmo->scale = scale;
    return ENGINE_RESULT_OK;
}

EngineResult editor_gizmo_set_tool(
    EditorGizmo *gizmo,
    EditorTool tool)
{
    if (gizmo == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    gizmo->tool = tool;
    return ENGINE_RESULT_OK;
}

EngineResult editor_gizmo_set_mode(
    EditorGizmo *gizmo,
    EditorMode mode)
{
    if (gizmo == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    gizmo->mode = mode;
    return ENGINE_RESULT_OK;
}

EngineResult editor_gizmo_test_ray(
    EditorGizmo *gizmo,
    Ray3 ray,
    EditorGizmoAxis *out_axis,
    float *out_distance)
{
    if (gizmo == NULL || out_axis == NULL || out_distance == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_axis = EDITOR_GIZMO_AXIS_NONE;
    *out_distance = EDITOR_F32_ZERO;

    float threshold = gizmo->handle_radius + EDITOR_GIZMO_RAY_HIT_PADDING;
    float closest_dist = threshold;
    EditorGizmoAxis hit_axis = EDITOR_GIZMO_AXIS_NONE;
    float hit_ray_t = EDITOR_F32_ZERO;

    Vec3 axis_x_end = vec3_add(gizmo->position, vec3_create(gizmo->handle_length, EDITOR_F32_ZERO, EDITOR_F32_ZERO));
    float ray_t_x = EDITOR_F32_ZERO;
    float dist_x = gizmo_ray_segment_dist(ray, gizmo->position, axis_x_end, &ray_t_x);
    if (dist_x < closest_dist) {
        closest_dist = dist_x;
        hit_axis = EDITOR_GIZMO_AXIS_X;
        hit_ray_t = ray_t_x;
    }

    Vec3 axis_y_end = vec3_add(gizmo->position, vec3_create(EDITOR_F32_ZERO, gizmo->handle_length, EDITOR_F32_ZERO));
    float ray_t_y = EDITOR_F32_ZERO;
    float dist_y = gizmo_ray_segment_dist(ray, gizmo->position, axis_y_end, &ray_t_y);
    if (dist_y < closest_dist) {
        closest_dist = dist_y;
        hit_axis = EDITOR_GIZMO_AXIS_Y;
        hit_ray_t = ray_t_y;
    }

    if (gizmo->mode == EDITOR_MODE_3D) {
        Vec3 axis_z_end = vec3_add(gizmo->position, vec3_create(EDITOR_F32_ZERO, EDITOR_F32_ZERO, gizmo->handle_length));
        float ray_t_z = EDITOR_F32_ZERO;
        float dist_z = gizmo_ray_segment_dist(ray, gizmo->position, axis_z_end, &ray_t_z);
        if (dist_z < closest_dist) {
            closest_dist = dist_z;
            hit_axis = EDITOR_GIZMO_AXIS_Z;
            hit_ray_t = ray_t_z;
        }
    }

    gizmo->hovered_axis = hit_axis;
    *out_axis = hit_axis;
    *out_distance = hit_ray_t;
    return ENGINE_RESULT_OK;
}

EngineResult editor_gizmo_set_active_axis(
    EditorGizmo *gizmo,
    EditorGizmoAxis axis)
{
    if (gizmo == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    gizmo->active_axis = axis;
    return ENGINE_RESULT_OK;
}
