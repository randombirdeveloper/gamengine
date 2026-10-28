#ifndef MATH_TRANSFORM2D_ADAPTER_H
#define MATH_TRANSFORM2D_ADAPTER_H

#include "math/math_defs.h"

Pose2D pose2d_identity(void);
Pose2D pose2d_create(Vec2 position, float rotation_rad, Vec2 scale, float z_order);
Transform3D pose2d_to_transform3d(const Pose2D *pose);
Pose2D pose2d_from_transform3d(const Transform3D *transform);
Mat4 pose2d_to_mat4(const Pose2D *pose);

#endif
