#include "math/vec2.h"
#include <math.h>

Vec2 vec2_zero(void)
{
    Vec2 v = {MATH_ZERO_F32, MATH_ZERO_F32};
    return v;
}

Vec2 vec2_one(void)
{
    Vec2 v = {MATH_ONE_F32, MATH_ONE_F32};
    return v;
}

Vec2 vec2_create(float x, float y)
{
    Vec2 v = {x, y};
    return v;
}

Vec2 vec2_add(Vec2 a, Vec2 b)
{
    Vec2 v = {a.x + b.x, a.y + b.y};
    return v;
}

Vec2 vec2_sub(Vec2 a, Vec2 b)
{
    Vec2 v = {a.x - b.x, a.y - b.y};
    return v;
}

Vec2 vec2_mul(Vec2 a, Vec2 b)
{
    Vec2 v = {a.x * b.x, a.y * b.y};
    return v;
}

Vec2 vec2_div(Vec2 a, Vec2 b)
{
    Vec2 v = {
        (b.x != MATH_ZERO_F32) ? (a.x / b.x) : MATH_ZERO_F32,
        (b.y != MATH_ZERO_F32) ? (a.y / b.y) : MATH_ZERO_F32};
    return v;
}

Vec2 vec2_scale(Vec2 v, float s)
{
    Vec2 r = {v.x * s, v.y * s};
    return r;
}

float vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

float vec2_length_sq(Vec2 v)
{
    return v.x * v.x + v.y * v.y;
}

float vec2_length(Vec2 v)
{
    return sqrtf(v.x * v.x + v.y * v.y);
}

float vec2_distance_sq(Vec2 a, Vec2 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx * dx + dy * dy;
}

float vec2_distance(Vec2 a, Vec2 b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

Vec2 vec2_normalize(Vec2 v)
{
    float len = sqrtf(v.x * v.x + v.y * v.y);
    if (len <= MATH_EPSILON_F32) {
        return vec2_zero();
    }
    float inv_len = MATH_ONE_F32 / len;
    Vec2 r = {v.x * inv_len, v.y * inv_len};
    return r;
}

Vec2 vec2_lerp(Vec2 a, Vec2 b, float t)
{
    Vec2 r = {
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t};
    return r;
}

bool vec2_approx_eq(Vec2 a, Vec2 b, float epsilon)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float adx = (dx < MATH_ZERO_F32) ? -dx : dx;
    float ady = (dy < MATH_ZERO_F32) ? -dy : dy;
    return (adx <= epsilon) && (ady <= epsilon);
}

Vec2 vec2_perpendicular(Vec2 v)
{
    Vec2 r = {-v.y, v.x};
    return r;
}

Vec2 vec2_reflect(Vec2 v, Vec2 normal)
{
    float d = vec2_dot(v, normal);
    Vec2 r = {
        v.x - MATH_TWO_F32 * d * normal.x,
        v.y - MATH_TWO_F32 * d * normal.y};
    return r;
}
