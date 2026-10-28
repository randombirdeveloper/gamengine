#include "math/quat.h"
#include "math/vec3.h"
#include <math.h>

Quat quat_identity(void)
{
    Quat q = {MATH_ZERO_F32, MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32};
    return q;
}

Quat quat_create(float x, float y, float z, float w)
{
    Quat q = {x, y, z, w};
    return q;
}

Quat quat_from_axis_angle(Vec3 axis, float radians)
{
    float half = radians * MATH_HALF_F32;
    float s = sinf(half);
    Vec3 norm_axis = vec3_normalize(axis);
    Quat q = {
        norm_axis.x * s,
        norm_axis.y * s,
        norm_axis.z * s,
        cosf(half)
    };
    return q;
}

Quat quat_from_euler(float pitch_rad, float yaw_rad, float roll_rad)
{
    float half_p = pitch_rad * MATH_HALF_F32;
    float half_y = yaw_rad * MATH_HALF_F32;
    float half_r = roll_rad * MATH_HALF_F32;

    float cp = cosf(half_p);
    float sp = sinf(half_p);
    float cy = cosf(half_y);
    float sy = sinf(half_y);
    float cr = cosf(half_r);
    float sr = sinf(half_r);

    Quat q;
    q.w = (cp * cy * cr) + (sp * sy * sr);
    q.x = (sp * cy * cr) - (cp * sy * sr);
    q.y = (cp * sy * cr) + (sp * cy * sr);
    q.z = (cp * cy * sr) - (sp * sy * cr);
    return q;
}

Quat quat_mul(Quat a, Quat b)
{
    Quat q;
    q.x = (a.w * b.x) + (a.x * b.w) + (a.y * b.z) - (a.z * b.y);
    q.y = (a.w * b.y) - (a.x * b.z) + (a.y * b.w) + (a.z * b.x);
    q.z = (a.w * b.z) + (a.x * b.y) - (a.y * b.x) + (a.z * b.w);
    q.w = (a.w * b.w) - (a.x * b.x) - (a.y * b.y) - (a.z * b.z);
    return q;
}

float quat_dot(Quat a, Quat b)
{
    return (a.x * b.x) + (a.y * b.y) + (a.z * b.z) + (a.w * b.w);
}

float quat_length_sq(Quat q)
{
    return quat_dot(q, q);
}

float quat_length(Quat q)
{
    return sqrtf(quat_length_sq(q));
}

Quat quat_normalize(Quat q)
{
    float len = quat_length(q);
    if (len < MATH_EPSILON_F32) {
        return quat_identity();
    }
    float inv = MATH_ONE_F32 / len;
    Quat res = {q.x * inv, q.y * inv, q.z * inv, q.w * inv};
    return res;
}

Quat quat_conjugate(Quat q)
{
    Quat res = {-q.x, -q.y, -q.z, q.w};
    return res;
}

Quat quat_inverse(Quat q)
{
    float len_sq = quat_length_sq(q);
    if (len_sq < MATH_EPSILON_F32) {
        return quat_identity();
    }
    float inv = MATH_ONE_F32 / len_sq;
    Quat res = {-q.x * inv, -q.y * inv, -q.z * inv, q.w * inv};
    return res;
}

Vec3 quat_rotate_vec3(Quat q, Vec3 v)
{
    Vec3 u = {q.x, q.y, q.z};
    Vec3 uv = vec3_cross(u, v);
    Vec3 uuv = vec3_cross(u, uv);

    Vec3 t = vec3_scale(uv, MATH_TWO_F32 * q.w);
    Vec3 uuv_scaled = vec3_scale(uuv, MATH_TWO_F32);
    return vec3_add(v, vec3_add(t, uuv_scaled));
}

Quat quat_slerp(Quat a, Quat b, float t)
{
    float cos_theta = quat_dot(a, b);
    Quat b_adjusted = b;

    if (cos_theta < MATH_ZERO_F32) {
        b_adjusted.x = -b.x;
        b_adjusted.y = -b.y;
        b_adjusted.z = -b.z;
        b_adjusted.w = -b.w;
        cos_theta = -cos_theta;
    }

    if (cos_theta > SLERP_THRESHOLD_F32) {
        Quat res = {
            a.x + t * (b_adjusted.x - a.x),
            a.y + t * (b_adjusted.y - a.y),
            a.z + t * (b_adjusted.z - a.z),
            a.w + t * (b_adjusted.w - a.w)
        };
        return quat_normalize(res);
    }

    float theta = acosf(cos_theta);
    float sin_theta = sinf(theta);
    float scale_a = sinf((MATH_ONE_F32 - t) * theta) / sin_theta;
    float scale_b = sinf(t * theta) / sin_theta;

    Quat res = {
        (scale_a * a.x) + (scale_b * b_adjusted.x),
        (scale_a * a.y) + (scale_b * b_adjusted.y),
        (scale_a * a.z) + (scale_b * b_adjusted.z),
        (scale_a * a.w) + (scale_b * b_adjusted.w)
    };
    return res;
}

bool quat_approx_eq(Quat a, Quat b, float tolerance)
{
    float d = fabsf(quat_dot(a, b));
    return d >= (MATH_ONE_F32 - tolerance);
}
