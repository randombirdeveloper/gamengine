#include "math/scalar_ops.h"
#include <math.h>
#include "core/core_defs.h"

float math_min_f32(float a, float b)
{
    return (a < b) ? a : b;
}

float math_max_f32(float a, float b)
{
    return (a > b) ? a : b;
}

float math_clamp_f32(float v, float min_val, float max_val)
{
    if (v < min_val) {
        return min_val;
    }
    if (v > max_val) {
        return max_val;
    }
    return v;
}

float math_lerp_f32(float a, float b, float t)
{
    return a + (b - a) * t;
}

float math_deg_to_rad_f32(float deg)
{
    return deg * MATH_DEG_TO_RAD_F32;
}

float math_rad_to_deg_f32(float rad)
{
    return rad * MATH_RAD_TO_DEG_F32;
}

bool math_approx_eq_f32(float a, float b, float epsilon)
{
    float diff = a - b;
    float abs_diff = (diff < MATH_ZERO_F32) ? -diff : diff;
    return abs_diff <= epsilon;
}

float math_sign_f32(float v)
{
    if (v > MATH_ZERO_F32) {
        return MATH_ONE_F32;
    }
    if (v < MATH_ZERO_F32) {
        return MATH_NEGATIVE_ONE_F32;
    }
    return MATH_ZERO_F32;
}

float math_smoothstep_f32(float edge0, float edge1, float x)
{
    float diff = edge1 - edge0;
    float abs_diff = (diff < MATH_ZERO_F32) ? -diff : diff;
    if (abs_diff <= MATH_EPSILON_F32) {
        return (x >= edge1) ? MATH_ONE_F32 : MATH_ZERO_F32;
    }
    float t = math_clamp_f32((x - edge0) / diff, MATH_ZERO_F32, MATH_ONE_F32);
    return t * t * (MATH_THREE_F32 - MATH_TWO_F32 * t);
}

float math_wrap_angle_f32(float rad)
{
    float wrapped = fmodf(rad, MATH_TWO_PI_F32);
    if (wrapped > MATH_PI_F32) {
        wrapped -= MATH_TWO_PI_F32;
    } else if (wrapped < -MATH_PI_F32) {
        wrapped += MATH_TWO_PI_F32;
    }
    return wrapped;
}

float math_abs_f32(float v)
{
    return (v < MATH_ZERO_F32) ? -v : v;
}

float math_sqrt_f32(float v)
{
    return (v <= MATH_ZERO_F32) ? MATH_ZERO_F32 : sqrtf(v);
}
