#ifndef MATH_MAT4_H
#define MATH_MAT4_H

#include "math/math_defs.h"

Mat4 mat4_identity(void);
Mat4 mat4_zero(void);
Mat4 mat4_from_translation(Vec3 translation);
Mat4 mat4_from_scale(Vec3 scale);
Mat4 mat4_from_quat(Quat rotation);
Mat4 mat4_from_trs(Vec3 translation, Quat rotation, Vec3 scale);
Mat4 mat4_mul(Mat4 a, Mat4 b);
Vec3 mat4_transform_vec3(Mat4 m, Vec3 v);
Vec3 mat4_transform_vec3_dir(Mat4 m, Vec3 v);
Vec4 mat4_transform_vec4(Mat4 m, Vec4 v);
Mat4 mat4_transpose(Mat4 m);
float mat4_determinant(Mat4 m);
bool mat4_inverse(Mat4 m, Mat4 *out_inv);
Mat4 mat4_ortho_rh_zo(float left, float right, float bottom, float top, float near_z, float far_z);
Mat4 mat4_perspective_rh_zo(float fov_y_rad, float aspect_ratio, float near_z, float far_z);
Mat4 mat4_look_at_rh(Vec3 eye, Vec3 target, Vec3 up);

#endif
