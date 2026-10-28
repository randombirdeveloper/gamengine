#ifndef MATH_VEC4_H
#define MATH_VEC4_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "math/math_defs.h"

ENGINE_NODISCARD Vec4 vec4_zero(void);

ENGINE_NODISCARD Vec4 vec4_one(void);

ENGINE_NODISCARD Vec4 vec4_create(float x, float y, float z, float w);

ENGINE_NODISCARD Vec4 vec4_from_vec3(Vec3 v, float w);

ENGINE_NODISCARD Vec3 vec4_to_vec3(Vec4 v);

ENGINE_NODISCARD Vec4 vec4_add(Vec4 a, Vec4 b);

ENGINE_NODISCARD Vec4 vec4_sub(Vec4 a, Vec4 b);

ENGINE_NODISCARD Vec4 vec4_mul(Vec4 a, Vec4 b);

ENGINE_NODISCARD Vec4 vec4_scale(Vec4 v, float s);

ENGINE_NODISCARD float vec4_dot(Vec4 a, Vec4 b);

ENGINE_NODISCARD float vec4_length_sq(Vec4 v);

ENGINE_NODISCARD float vec4_length(Vec4 v);

ENGINE_NODISCARD Vec4 vec4_normalize(Vec4 v);

ENGINE_NODISCARD Vec4 vec4_lerp(Vec4 a, Vec4 b, float t);

ENGINE_NODISCARD bool vec4_approx_eq(Vec4 a, Vec4 b, float epsilon);

#endif
