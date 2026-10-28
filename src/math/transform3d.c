#include "math/transform3d.h"
#include "math/vec3.h"
#include "math/quat.h"
#include "math/mat4.h"

Transform3D transform3d_identity(void)
{
    Transform3D t;
    t.position = vec3_zero();
    t.rotation = quat_identity();
    t.scale = vec3_one();
    return t;
}

Transform3D transform3d_create(Vec3 position, Quat rotation, Vec3 scale)
{
    Transform3D t;
    t.position = position;
    t.rotation = rotation;
    t.scale = scale;
    return t;
}

Mat4 transform3d_to_mat4(const Transform3D *transform)
{
    if (transform == NULL) {
        return mat4_identity();
    }
    return mat4_from_trs(transform->position, transform->rotation, transform->scale);
}

Vec3 transform3d_transform_point(const Transform3D *transform, Vec3 point)
{
    if (transform == NULL) {
        return point;
    }
    Vec3 scaled = vec3_mul(transform->scale, point);
    Vec3 rotated = quat_rotate_vec3(transform->rotation, scaled);
    return vec3_add(transform->position, rotated);
}

Vec3 transform3d_transform_direction(const Transform3D *transform, Vec3 direction)
{
    if (transform == NULL) {
        return direction;
    }
    Vec3 scaled = vec3_mul(transform->scale, direction);
    return quat_rotate_vec3(transform->rotation, scaled);
}

Transform3D transform3d_combine(const Transform3D *parent, const Transform3D *child)
{
    if (parent == NULL && child == NULL) {
        return transform3d_identity();
    }
    if (parent == NULL) {
        return *child;
    }
    if (child == NULL) {
        return *parent;
    }

    Transform3D res;
    res.scale = vec3_mul(parent->scale, child->scale);
    res.rotation = quat_mul(parent->rotation, child->rotation);

    Vec3 scaled_child_pos = vec3_mul(parent->scale, child->position);
    Vec3 rotated_child_pos = quat_rotate_vec3(parent->rotation, scaled_child_pos);
    res.position = vec3_add(parent->position, rotated_child_pos);

    return res;
}
