#include "math/transform2d_adapter.h"
#include "math/transform3d.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/quat.h"
#include <math.h>

Pose2D pose2d_identity(void)
{
    Pose2D p;
    p.position = vec2_zero();
    p.rotation_rad = MATH_ZERO_F32;
    p.scale = vec2_one();
    p.z_order = MATH_ZERO_F32;
    return p;
}

Pose2D pose2d_create(Vec2 position, float rotation_rad, Vec2 scale, float z_order)
{
    Pose2D p;
    p.position = position;
    p.rotation_rad = rotation_rad;
    p.scale = scale;
    p.z_order = z_order;
    return p;
}

Transform3D pose2d_to_transform3d(const Pose2D *pose)
{
    if (pose == NULL) {
        return transform3d_identity();
    }
    Vec3 pos = vec3_create(pose->position.x, pose->position.y, pose->z_order);
    Vec3 z_axis = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Quat rot = quat_from_axis_angle(z_axis, pose->rotation_rad);
    Vec3 scale = vec3_create(pose->scale.x, pose->scale.y, MATH_ONE_F32);
    return transform3d_create(pos, rot, scale);
}

Pose2D pose2d_from_transform3d(const Transform3D *transform)
{
    if (transform == NULL) {
        return pose2d_identity();
    }
    Pose2D p;
    p.position = vec2_create(transform->position.x, transform->position.y);
    p.scale = vec2_create(transform->scale.x, transform->scale.y);
    p.z_order = transform->position.z;

    Quat q = transform->rotation;
    float siny_cosp = MATH_TWO_F32 * ((q.w * q.z) + (q.x * q.y));
    float cosy_cosp = MATH_ONE_F32 - MATH_TWO_F32 * ((q.y * q.y) + (q.z * q.z));
    p.rotation_rad = atan2f(siny_cosp, cosy_cosp);

    return p;
}

Mat4 pose2d_to_mat4(const Pose2D *pose)
{
    Transform3D t = pose2d_to_transform3d(pose);
    return transform3d_to_mat4(&t);
}
