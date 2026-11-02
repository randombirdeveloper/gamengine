#include "math/ray3.h"
#include "math/vec3.h"
#include "core/core_defs.h"
#include <math.h>
#include <float.h>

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
    Ray3AabbContact contact = {0};
    if (!ray3_intersect_aabb_contact(ray, box, true, &contact)) { return false; }
    if (out_t_min != NULL) {
        *out_t_min = (float)fmin(fmax(contact.entry, DOUBLE_ZERO), (double)FLT_MAX);
    }
    if (out_t_max != NULL) {
        *out_t_max = (float)fmin(contact.exit, (double)FLT_MAX);
    }
    return true;
}

bool ray3_intersect_aabb_contact(Ray3 ray, AABB3 box, bool include_boundary, Ray3AabbContact *out_contact)
{
    float origins[RAY3_AXIS_COUNT] = {ray.origin.x, ray.origin.y, ray.origin.z};
    float directions[RAY3_AXIS_COUNT] = {ray.direction.x, ray.direction.y, ray.direction.z};
    float minimums[RAY3_AXIS_COUNT] = {box.min.x, box.min.y, box.min.z};
    float maximums[RAY3_AXIS_COUNT] = {box.max.x, box.max.y, box.max.z};
    Ray3AabbContact contact = {0};
    contact.entry = -DBL_MAX;
    contact.exit = DBL_MAX;
    float normals[RAY3_AXIS_COUNT] = {0};
    bool moving = false;
    for (size_t axis = INDEX_FIRST; axis < RAY3_AXIS_COUNT; axis += INDEX_STEP) {
        if (!isfinite(origins[axis]) || !isfinite(directions[axis]) || !isfinite(minimums[axis]) ||
            !isfinite(maximums[axis]) || minimums[axis] > maximums[axis]) { return false; }
        double direction = directions[axis];
        if (direction == DOUBLE_ZERO) {
            if (include_boundary ? (origins[axis] < minimums[axis] || origins[axis] > maximums[axis]) :
                (origins[axis] <= minimums[axis] || origins[axis] >= maximums[axis])) { return false; }
            continue;
        }
        moving = true;
        double first = ((double)minimums[axis] - (double)origins[axis]) / direction;
        double last = ((double)maximums[axis] - (double)origins[axis]) / direction;
        double near = fmin(first, last);
        double far = fmax(first, last);
        if (near > contact.entry) {
            contact.entry = near;
            for (size_t component = INDEX_FIRST; component < RAY3_AXIS_COUNT; component += INDEX_STEP) {
                normals[component] = MATH_ZERO_F32;
            }
            normals[axis] = (first > last) ? MATH_ONE_F32 : -MATH_ONE_F32;
        }
        if (far < contact.exit) { contact.exit = far; }
        if (contact.entry > contact.exit || contact.exit < DOUBLE_ZERO ||
            (!include_boundary && contact.entry == contact.exit)) { return false; }
    }
    if (!moving) { return false; }
    contact.normal = vec3_create(normals[U32_ZERO], normals[U32_ONE], normals[U32_TWO]);
    if (out_contact != NULL) { *out_contact = contact; }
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
