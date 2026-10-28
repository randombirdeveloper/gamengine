#ifndef MATH_VEC2_H
#define MATH_VEC2_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "math/math_defs.h"

ENGINE_NODISCARD Vec2 vec2_zero(void);

ENGINE_NODISCARD Vec2 vec2_one(void);

ENGINE_NODISCARD Vec2 vec2_create(float x, float y);

ENGINE_NODISCARD Vec2 vec2_add(Vec2 a, Vec2 b);

ENGINE_NODISCARD Vec2 vec2_sub(Vec2 a, Vec2 b);

ENGINE_NODISCARD Vec2 vec2_mul(Vec2 a, Vec2 b);

ENGINE_NODISCARD Vec2 vec2_div(Vec2 a, Vec2 b);

ENGINE_NODISCARD Vec2 vec2_scale(Vec2 v, float s);

ENGINE_NODISCARD float vec2_dot(Vec2 a, Vec2 b);

ENGINE_NODISCARD float vec2_length_sq(Vec2 v);

ENGINE_NODISCARD float vec2_length(Vec2 v);

ENGINE_NODISCARD float vec2_distance_sq(Vec2 a, Vec2 b);

ENGINE_NODISCARD float vec2_distance(Vec2 a, Vec2 b);

ENGINE_NODISCARD Vec2 vec2_normalize(Vec2 v);

ENGINE_NODISCARD Vec2 vec2_lerp(Vec2 a, Vec2 b, float t);

ENGINE_NODISCARD bool vec2_approx_eq(Vec2 a, Vec2 b, float epsilon);

ENGINE_NODISCARD Vec2 vec2_perpendicular(Vec2 v);

ENGINE_NODISCARD Vec2 vec2_reflect(Vec2 v, Vec2 normal);

#endif
