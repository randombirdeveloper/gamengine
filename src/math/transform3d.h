#ifndef MATH_TRANSFORM3D_H
#define MATH_TRANSFORM3D_H

#include "math/math_defs.h"

Transform3D transform3d_identity(void);
Transform3D transform3d_create(Vec3 position, Quat rotation, Vec3 scale);
Mat4 transform3d_to_mat4(const Transform3D *transform);
Vec3 transform3d_transform_point(const Transform3D *transform, Vec3 point);
Vec3 transform3d_transform_direction(const Transform3D *transform, Vec3 direction);
Transform3D transform3d_combine(const Transform3D *parent, const Transform3D *child);
bool transform3d_from_mat4(Mat4 matrix, Transform3D *out_transform);

#endif
