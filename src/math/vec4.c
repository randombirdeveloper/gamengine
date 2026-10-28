#include "math/vec4.h"
#include <math.h>

Vec4 vec4_zero(void)
{
    Vec4 v = {MATH_ZERO_F32, MATH_ZERO_F32, MATH_ZERO_F32, MATH_ZERO_F32};
    return v;
}

Vec4 vec4_one(void)
{
    Vec4 v = {MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32, MATH_ONE_F32};
    return v;
}

Vec4 vec4_create(float x, float y, float z, float w)
{
    Vec4 v = {x, y, z, w};
    return v;
}

Vec4 vec4_from_vec3(Vec3 v, float w)
{
    Vec4 r = {v.x, v.y, v.z, w};
    return r;
}

Vec3 vec4_to_vec3(Vec4 v)
{
    Vec3 r = {v.x, v.y, v.z};
    return r;
}

Vec4 vec4_add(Vec4 a, Vec4 b)
{
    Vec4 r = {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
    return r;
}

Vec4 vec4_sub(Vec4 a, Vec4 b)
{
    Vec4 r = {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
    return r;
}

Vec4 vec4_mul(Vec4 a, Vec4 b)
{
    Vec4 r = {a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w};
    return r;
}

Vec4 vec4_scale(Vec4 v, float s)
{
    Vec4 r = {v.x * s, v.y * s, v.z * s, v.w * s};
    return r;
}

float vec4_dot(Vec4 a, Vec4 b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

float vec4_length_sq(Vec4 v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w;
}

float vec4_length(Vec4 v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
}

Vec4 vec4_normalize(Vec4 v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    if (len <= MATH_EPSILON_F32) {
        return vec4_zero();
    }
    float inv_len = MATH_ONE_F32 / len;
    Vec4 r = {v.x * inv_len, v.y * inv_len, v.z * inv_len, v.w * inv_len};
    return r;
}

Vec4 vec4_lerp(Vec4 a, Vec4 b, float t)
{
    Vec4 r = {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t,
        a.w + (b.w - a.w) * t};
    return r;
}

bool vec4_approx_eq(Vec4 a, Vec4 b, float epsilon)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    float dw = a.w - b.w;
    float adx = (dx < MATH_ZERO_F32) ? -dx : dx;
    float ady = (dy < MATH_ZERO_F32) ? -dy : dy;
    float adz = (dz < MATH_ZERO_F32) ? -dz : dz;
    float adw = (dw < MATH_ZERO_F32) ? -dw : dw;
    return (adx <= epsilon) && (ady <= epsilon) && (adz <= epsilon) && (adw <= epsilon);
}
