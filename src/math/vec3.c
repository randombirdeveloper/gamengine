#include "math/vec3.h"
#include <math.h>

Vec3 vec3_zero(void)
{
    Vec3 v = {MATH_ZERO_F32, MATH_ZERO_F32, MATH_ZERO_F32};
    return v;
}

Vec3 vec3_one(void)
{
    Vec3 v = {MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32};
    return v;
}

Vec3 vec3_up(void)
{
    Vec3 v = {MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32};
    return v;
}

Vec3 vec3_down(void)
{
    Vec3 v = {MATH_ZERO_F32, MATH_NEGATIVE_ONE_F32, MATH_ZERO_F32};
    return v;
}

Vec3 vec3_right(void)
{
    Vec3 v = {MATH_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32};
    return v;
}

Vec3 vec3_left(void)
{
    Vec3 v = {MATH_NEGATIVE_ONE_F32, MATH_ZERO_F32, MATH_ZERO_F32};
    return v;
}

Vec3 vec3_forward(void)
{
    Vec3 v = {MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32};
    return v;
}

Vec3 vec3_back(void)
{
    Vec3 v = {MATH_ZERO_F32, MATH_ZERO_F32, MATH_NEGATIVE_ONE_F32};
    return v;
}

Vec3 vec3_create(float x, float y, float z)
{
    Vec3 v = {x, y, z};
    return v;
}

Vec3 vec3_from_vec2(Vec2 v, float z)
{
    Vec3 r = {v.x, v.y, z};
    return r;
}

Vec2 vec3_to_vec2(Vec3 v)
{
    Vec2 r = {v.x, v.y};
    return r;
}

Vec3 vec3_add(Vec3 a, Vec3 b)
{
    Vec3 r = {a.x + b.x, a.y + b.y, a.z + b.z};
    return r;
}

Vec3 vec3_sub(Vec3 a, Vec3 b)
{
    Vec3 r = {a.x - b.x, a.y - b.y, a.z - b.z};
    return r;
}

Vec3 vec3_mul(Vec3 a, Vec3 b)
{
    Vec3 r = {a.x * b.x, a.y * b.y, a.z * b.z};
    return r;
}

Vec3 vec3_div(Vec3 a, Vec3 b)
{
    Vec3 r = {
        (b.x != MATH_ZERO_F32) ? (a.x / b.x) : MATH_ZERO_F32,
        (b.y != MATH_ZERO_F32) ? (a.y / b.y) : MATH_ZERO_F32,
        (b.z != MATH_ZERO_F32) ? (a.z / b.z) : MATH_ZERO_F32};
    return r;
}

Vec3 vec3_scale(Vec3 v, float s)
{
    Vec3 r = {v.x * s, v.y * s, v.z * s};
    return r;
}

float vec3_dot(Vec3 a, Vec3 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b)
{
    Vec3 r = {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x};
    return r;
}

float vec3_length_sq(Vec3 v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

float vec3_length(Vec3 v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

float vec3_distance_sq(Vec3 a, Vec3 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

float vec3_distance(Vec3 a, Vec3 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return sqrtf(dx * dx + dy * dy + dz * dz);
}

Vec3 vec3_normalize(Vec3 v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    if (len <= MATH_EPSILON_F32) {
        return vec3_zero();
    }
    float inv_len = MATH_ONE_F32 / len;
    Vec3 r = {v.x * inv_len, v.y * inv_len, v.z * inv_len};
    return r;
}

Vec3 vec3_lerp(Vec3 a, Vec3 b, float t)
{
    Vec3 r = {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t};
    return r;
}

bool vec3_approx_eq(Vec3 a, Vec3 b, float epsilon)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    float adx = (dx < MATH_ZERO_F32) ? -dx : dx;
    float ady = (dy < MATH_ZERO_F32) ? -dy : dy;
    float adz = (dz < MATH_ZERO_F32) ? -dz : dz;
    return (adx <= epsilon) && (ady <= epsilon) && (adz <= epsilon);
}

Vec3 vec3_reflect(Vec3 v, Vec3 normal)
{
    float d = vec3_dot(v, normal);
    Vec3 r = {
        v.x - MATH_TWO_F32 * d * normal.x,
        v.y - MATH_TWO_F32 * d * normal.y,
        v.z - MATH_TWO_F32 * d * normal.z};
    return r;
}
