#ifndef MATH_VEC3_H
#define MATH_VEC3_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "math/math_defs.h"

ENGINE_NODISCARD Vec3 vec3_zero(void);

ENGINE_NODISCARD Vec3 vec3_one(void);

ENGINE_NODISCARD Vec3 vec3_up(void);

ENGINE_NODISCARD Vec3 vec3_down(void);

ENGINE_NODISCARD Vec3 vec3_right(void);

ENGINE_NODISCARD Vec3 vec3_left(void);

ENGINE_NODISCARD Vec3 vec3_forward(void);

ENGINE_NODISCARD Vec3 vec3_back(void);

ENGINE_NODISCARD Vec3 vec3_create(float x, float y, float z);

ENGINE_NODISCARD Vec3 vec3_from_vec2(Vec2 v, float z);

ENGINE_NODISCARD Vec2 vec3_to_vec2(Vec3 v);

ENGINE_NODISCARD Vec3 vec3_add(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_sub(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_mul(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_div(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_scale(Vec3 v, float s);

ENGINE_NODISCARD float vec3_dot(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_cross(Vec3 a, Vec3 b);

ENGINE_NODISCARD float vec3_length_sq(Vec3 v);

ENGINE_NODISCARD float vec3_length(Vec3 v);

ENGINE_NODISCARD float vec3_distance_sq(Vec3 a, Vec3 b);

ENGINE_NODISCARD float vec3_distance(Vec3 a, Vec3 b);

ENGINE_NODISCARD Vec3 vec3_normalize(Vec3 v);

ENGINE_NODISCARD Vec3 vec3_lerp(Vec3 a, Vec3 b, float t);

ENGINE_NODISCARD bool vec3_approx_eq(Vec3 a, Vec3 b, float epsilon);

ENGINE_NODISCARD Vec3 vec3_reflect(Vec3 v, Vec3 normal);

#endif
