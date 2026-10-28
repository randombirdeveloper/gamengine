#include "math/aabb3.h"
#include "math/vec3.h"
#include "math/mat4.h"
#include <math.h>

AABB3 aabb3_create(Vec3 min, Vec3 max)
{
    AABB3 box;
    box.min.x = fminf(min.x, max.x);
    box.min.y = fminf(min.y, max.y);
    box.min.z = fminf(min.z, max.z);
    box.max.x = fmaxf(min.x, max.x);
    box.max.y = fmaxf(min.y, max.y);
    box.max.z = fmaxf(min.z, max.z);
    return box;
}

AABB3 aabb3_from_center_extents(Vec3 center, Vec3 half_extents)
{
    AABB3 box;
    box.min = vec3_sub(center, half_extents);
    box.max = vec3_add(center, half_extents);
    return box;
}

Vec3 aabb3_center(AABB3 box)
{
    return vec3_scale(vec3_add(box.min, box.max), MATH_HALF_F32);
}

Vec3 aabb3_extents(AABB3 box)
{
    return vec3_sub(box.max, box.min);
}

Vec3 aabb3_half_extents(AABB3 box)
{
    return vec3_scale(aabb3_extents(box), MATH_HALF_F32);
}

bool aabb3_contains_point(AABB3 box, Vec3 point)
{
    return point.x >= box.min.x && point.x <= box.max.x &&
           point.y >= box.min.y && point.y <= box.max.y &&
           point.z >= box.min.z && point.z <= box.max.z;
}

bool aabb3_contains_aabb(AABB3 container, AABB3 target)
{
    return target.min.x >= container.min.x && target.max.x <= container.max.x &&
           target.min.y >= container.min.y && target.max.y <= container.max.y &&
           target.min.z >= container.min.z && target.max.z <= container.max.z;
}

bool aabb3_intersects(AABB3 a, AABB3 b)
{
    return !(a.max.x < b.min.x || a.min.x > b.max.x ||
             a.max.y < b.min.y || a.min.y > b.max.y ||
             a.max.z < b.min.z || a.min.z > b.max.z);
}

AABB3 aabb3_merge(AABB3 a, AABB3 b)
{
    AABB3 box;
    box.min.x = fminf(a.min.x, b.min.x);
    box.min.y = fminf(a.min.y, b.min.y);
    box.min.z = fminf(a.min.z, b.min.z);
    box.max.x = fmaxf(a.max.x, b.max.x);
    box.max.y = fmaxf(a.max.y, b.max.y);
    box.max.z = fmaxf(a.max.z, b.max.z);
    return box;
}

AABB3 aabb3_expand_point(AABB3 box, Vec3 point)
{
    AABB3 res;
    res.min.x = fminf(box.min.x, point.x);
    res.min.y = fminf(box.min.y, point.y);
    res.min.z = fminf(box.min.z, point.z);
    res.max.x = fmaxf(box.max.x, point.x);
    res.max.y = fmaxf(box.max.y, point.y);
    res.max.z = fmaxf(box.max.z, point.z);
    return res;
}

AABB3 aabb3_transform(AABB3 box, Mat4 transform)
{
    Vec3 center = aabb3_center(box);
    Vec3 half_e = aabb3_half_extents(box);

    Vec3 new_center = mat4_transform_vec3(transform, center);
    Vec3 new_half_e;
    new_half_e.x = fabsf(transform.m[MAT4_IDX_0]) * half_e.x +
                   fabsf(transform.m[MAT4_IDX_4]) * half_e.y +
                   fabsf(transform.m[MAT4_IDX_8]) * half_e.z;
    new_half_e.y = fabsf(transform.m[MAT4_IDX_1]) * half_e.x +
                   fabsf(transform.m[MAT4_IDX_5]) * half_e.y +
                   fabsf(transform.m[MAT4_IDX_9]) * half_e.z;
    new_half_e.z = fabsf(transform.m[MAT4_IDX_2]) * half_e.x +
                   fabsf(transform.m[MAT4_IDX_6]) * half_e.y +
                   fabsf(transform.m[MAT4_IDX_10]) * half_e.z;

    return aabb3_from_center_extents(new_center, new_half_e);
}
