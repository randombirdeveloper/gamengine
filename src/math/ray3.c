#include "math/ray3.h"
#include "math/vec3.h"
#include "core/core_defs.h"
#include <math.h>

Ray3 ray3_create(Vec3 origin, Vec3 direction)
{
    Ray3 r;
    r.origin = origin;
    r.direction = vec3_normalize(direction);
    return r;
}

Vec3 ray3_at(Ray3 ray, float distance)
{
    return vec3_add(ray.origin, vec3_scale(ray.direction, distance));
}

bool ray3_intersect_plane(Ray3 ray, Plane3 plane, float *out_t)
{
    float denom = vec3_dot(plane.normal, ray.direction);
    if (fabsf(denom) < MATH_EPSILON_F32) {
        return false;
    }
    float t = -(vec3_dot(plane.normal, ray.origin) + plane.distance) / denom;
    if (t < MATH_ZERO_F32) {
        return false;
    }
    if (out_t != NULL) {
        *out_t = t;
    }
    return true;
}

bool ray3_intersect_aabb(Ray3 ray, AABB3 box, float *out_t_min, float *out_t_max)
{
    float t_min = RAY3_T_MIN_INIT;
    float t_max = RAY3_T_MAX_INIT;

    float o[RAY3_AXIS_COUNT] = {ray.origin.x, ray.origin.y, ray.origin.z};
    float d[RAY3_AXIS_COUNT] = {ray.direction.x, ray.direction.y, ray.direction.z};
    float b_min[RAY3_AXIS_COUNT] = {box.min.x, box.min.y, box.min.z};
    float b_max[RAY3_AXIS_COUNT] = {box.max.x, box.max.y, box.max.z};

    for (size_t i = INDEX_FIRST; i < RAY3_AXIS_COUNT; i += INDEX_STEP) {
        if (fabsf(d[i]) < MATH_EPSILON_F32) {
            if (o[i] < b_min[i] || o[i] > b_max[i]) {
                return false;
            }
        } else {
            float inv_d = MATH_ONE_F32 / d[i];
            float t1 = (b_min[i] - o[i]) * inv_d;
            float t2 = (b_max[i] - o[i]) * inv_d;
            float near_t = fminf(t1, t2);
            float far_t = fmaxf(t1, t2);
            t_min = fmaxf(t_min, near_t);
            t_max = fminf(t_max, far_t);
            if (t_min > t_max || t_max < MATH_ZERO_F32) {
                return false;
            }
        }
    }

    if (out_t_min != NULL) {
        *out_t_min = (t_min < MATH_ZERO_F32) ? MATH_ZERO_F32 : t_min;
    }
    if (out_t_max != NULL) {
        *out_t_max = t_max;
    }
    return true;
}

bool ray3_intersect_sphere(Ray3 ray, Vec3 sphere_center, float radius, float *out_t)
{
    Vec3 m = vec3_sub(ray.origin, sphere_center);
    float b = vec3_dot(m, ray.direction);
    float c = vec3_dot(m, m) - (radius * radius);

    if (c > MATH_ZERO_F32 && b > MATH_ZERO_F32) {
        return false;
    }

    float discr = (b * b) - c;
    if (discr < MATH_ZERO_F32) {
        return false;
    }

    float t = -b - sqrtf(discr);
    if (t < MATH_ZERO_F32) {
        t = MATH_ZERO_F32;
    }

    if (out_t != NULL) {
        *out_t = t;
    }
    return true;
}
