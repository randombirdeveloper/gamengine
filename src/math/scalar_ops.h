#ifndef MATH_SCALAR_OPS_H
#define MATH_SCALAR_OPS_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "math/math_defs.h"

ENGINE_NODISCARD float math_min_f32(float a, float b);

ENGINE_NODISCARD float math_max_f32(float a, float b);

ENGINE_NODISCARD float math_clamp_f32(float v, float min_val, float max_val);

ENGINE_NODISCARD float math_lerp_f32(float a, float b, float t);

ENGINE_NODISCARD float math_deg_to_rad_f32(float deg);

ENGINE_NODISCARD float math_rad_to_deg_f32(float rad);

ENGINE_NODISCARD bool math_approx_eq_f32(float a, float b, float epsilon);

ENGINE_NODISCARD float math_sign_f32(float v);

ENGINE_NODISCARD float math_smoothstep_f32(float edge0, float edge1, float x);

ENGINE_NODISCARD float math_wrap_angle_f32(float rad);

ENGINE_NODISCARD float math_abs_f32(float v);

ENGINE_NODISCARD float math_sqrt_f32(float v);

#endif
