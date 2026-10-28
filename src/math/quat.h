#ifndef MATH_QUAT_H
#define MATH_QUAT_H

#include "math/math_defs.h"

Quat quat_identity(void);
Quat quat_create(float x, float y, float z, float w);
Quat quat_from_axis_angle(Vec3 axis, float radians);
Quat quat_from_euler(float pitch_rad, float yaw_rad, float roll_rad);
Quat quat_mul(Quat a, Quat b);
float quat_dot(Quat a, Quat b);
float quat_length_sq(Quat q);
float quat_length(Quat q);
Quat quat_normalize(Quat q);
Quat quat_conjugate(Quat q);
Quat quat_inverse(Quat q);
Vec3 quat_rotate_vec3(Quat q, Vec3 v);
Quat quat_slerp(Quat a, Quat b, float t);
bool quat_approx_eq(Quat a, Quat b, float tolerance);

#endif
