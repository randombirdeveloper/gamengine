#include "math/frustum.h"
#include "math/vec3.h"
#include "core/core_defs.h"
#include <math.h>

static Plane3 normalize_plane(float a, float b, float c, float d)
{
    Plane3 p;
    float len = sqrtf((a * a) + (b * b) + (c * c));
    if (len > MATH_EPSILON_F32) {
        float inv_len = MATH_ONE_F32 / len;
        p.normal = vec3_create(a * inv_len, b * inv_len, c * inv_len);
        p.distance = d * inv_len;
    } else {
        p.normal = vec3_zero();
        p.distance = MATH_ZERO_F32;
    }
    return p;
}

Frustum frustum_from_view_proj(Mat4 vp)
{
    Frustum f;

    f.planes[FRUSTUM_PLANE_LEFT] = normalize_plane(
        vp.m[MAT4_IDX_3] + vp.m[MAT4_IDX_0],
        vp.m[MAT4_IDX_7] + vp.m[MAT4_IDX_4],
        vp.m[MAT4_IDX_11] + vp.m[MAT4_IDX_8],
        vp.m[MAT4_IDX_15] + vp.m[MAT4_IDX_12]);

    f.planes[FRUSTUM_PLANE_RIGHT] = normalize_plane(
        vp.m[MAT4_IDX_3] - vp.m[MAT4_IDX_0],
        vp.m[MAT4_IDX_7] - vp.m[MAT4_IDX_4],
        vp.m[MAT4_IDX_11] - vp.m[MAT4_IDX_8],
        vp.m[MAT4_IDX_15] - vp.m[MAT4_IDX_12]);

    f.planes[FRUSTUM_PLANE_BOTTOM] = normalize_plane(
        vp.m[MAT4_IDX_3] + vp.m[MAT4_IDX_1],
        vp.m[MAT4_IDX_7] + vp.m[MAT4_IDX_5],
        vp.m[MAT4_IDX_11] + vp.m[MAT4_IDX_9],
        vp.m[MAT4_IDX_15] + vp.m[MAT4_IDX_13]);

    f.planes[FRUSTUM_PLANE_TOP] = normalize_plane(
        vp.m[MAT4_IDX_3] - vp.m[MAT4_IDX_1],
        vp.m[MAT4_IDX_7] - vp.m[MAT4_IDX_5],
        vp.m[MAT4_IDX_11] - vp.m[MAT4_IDX_9],
        vp.m[MAT4_IDX_15] - vp.m[MAT4_IDX_13]);

    f.planes[FRUSTUM_PLANE_NEAR] = normalize_plane(
        vp.m[MAT4_IDX_2],
        vp.m[MAT4_IDX_6],
        vp.m[MAT4_IDX_10],
        vp.m[MAT4_IDX_14]);

    f.planes[FRUSTUM_PLANE_FAR] = normalize_plane(
        vp.m[MAT4_IDX_3] - vp.m[MAT4_IDX_2],
        vp.m[MAT4_IDX_7] - vp.m[MAT4_IDX_6],
        vp.m[MAT4_IDX_11] - vp.m[MAT4_IDX_10],
        vp.m[MAT4_IDX_15] - vp.m[MAT4_IDX_14]);

    return f;
}

bool frustum_contains_point(const Frustum *frustum, Vec3 point)
{
    if (frustum == NULL) {
        return false;
    }
    for (size_t i = INDEX_FIRST; i < FRUSTUM_PLANE_COUNT; i += INDEX_STEP) {
        float dist = vec3_dot(frustum->planes[i].normal, point) + frustum->planes[i].distance;
        if (dist < MATH_ZERO_F32) {
            return false;
        }
    }
    return true;
}

bool frustum_contains_sphere(const Frustum *frustum, Vec3 center, float radius)
{
    if (frustum == NULL) {
        return false;
    }
    for (size_t i = INDEX_FIRST; i < FRUSTUM_PLANE_COUNT; i += INDEX_STEP) {
        float dist = vec3_dot(frustum->planes[i].normal, center) + frustum->planes[i].distance;
        if (dist < -radius) {
            return false;
        }
    }
    return true;
}

bool frustum_contains_aabb(const Frustum *frustum, AABB3 box)
{
    if (frustum == NULL) {
        return false;
    }
    for (size_t i = INDEX_FIRST; i < FRUSTUM_PLANE_COUNT; i += INDEX_STEP) {
        Vec3 n = frustum->planes[i].normal;
        Vec3 p;
        p.x = (n.x >= MATH_ZERO_F32) ? box.max.x : box.min.x;
        p.y = (n.y >= MATH_ZERO_F32) ? box.max.y : box.min.y;
        p.z = (n.z >= MATH_ZERO_F32) ? box.max.z : box.min.z;

        float dist = vec3_dot(n, p) + frustum->planes[i].distance;
        if (dist < MATH_ZERO_F32) {
            return false;
        }
    }
    return true;
}
