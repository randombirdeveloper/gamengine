#include "math/transform3d.h"
#include <math.h>
#include "core/core_defs.h"
#include "math/transform3d_defs.h"
#include "math/vec3.h"
#include "math/quat.h"
#include "math/mat4.h"

static Quat rotation_from_basis(Vec3 x, Vec3 y, Vec3 z)
{
    float trace = x.x + y.y + z.z;
    Quat rotation = quat_identity();
    if (trace > MATH_ZERO_F32) {
        float divisor = sqrtf(trace + MATH_ONE_F32) * MATH_TWO_F32;
        rotation = quat_create((y.z - z.y) / divisor, (z.x - x.z) / divisor,
            (x.y - y.x) / divisor, divisor * TRANSFORM3D_QUARTER);
    } else if (x.x >= y.y && x.x >= z.z) {
        float divisor = sqrtf(MATH_ONE_F32 + x.x - y.y - z.z) * MATH_TWO_F32;
        rotation = quat_create(divisor * TRANSFORM3D_QUARTER, (y.x + x.y) / divisor,
            (z.x + x.z) / divisor, (y.z - z.y) / divisor);
    } else if (y.y >= z.z) {
        float divisor = sqrtf(MATH_ONE_F32 + y.y - x.x - z.z) * MATH_TWO_F32;
        rotation = quat_create((y.x + x.y) / divisor, divisor * TRANSFORM3D_QUARTER,
            (z.y + y.z) / divisor, (z.x - x.z) / divisor);
    } else {
        float divisor = sqrtf(MATH_ONE_F32 + z.z - x.x - y.y) * MATH_TWO_F32;
        rotation = quat_create((z.x + x.z) / divisor, (z.y + y.z) / divisor,
            divisor * TRANSFORM3D_QUARTER, (x.y - y.x) / divisor);
    }
    return quat_normalize(rotation);
}

bool transform3d_from_mat4(Mat4 matrix, Transform3D *out_transform)
{
    if (out_transform == NULL) { return false; }
    for (size_t index = INDEX_FIRST; index < MAT4_SIZE; index += INDEX_STEP) {
        if (!isfinite(matrix.m[index])) { return false; }
    }
    if (fabsf(matrix.m[MAT4_IDX_3]) > MATH_EPSILON_F32 || fabsf(matrix.m[MAT4_IDX_7]) > MATH_EPSILON_F32 ||
        fabsf(matrix.m[MAT4_IDX_11]) > MATH_EPSILON_F32 || fabsf(matrix.m[MAT4_IDX_15] - MATH_ONE_F32) > MATH_EPSILON_F32) { return false; }
    Vec3 x = vec3_create(matrix.m[MAT4_IDX_0], matrix.m[MAT4_IDX_1], matrix.m[MAT4_IDX_2]);
    Vec3 y = vec3_create(matrix.m[MAT4_IDX_4], matrix.m[MAT4_IDX_5], matrix.m[MAT4_IDX_6]);
    Vec3 z = vec3_create(matrix.m[MAT4_IDX_8], matrix.m[MAT4_IDX_9], matrix.m[MAT4_IDX_10]);
    Vec3 scale = vec3_create(vec3_length(x), vec3_length(y), vec3_length(z));
    if (!isfinite(scale.x) || !isfinite(scale.y) || !isfinite(scale.z) ||
        scale.x <= MATH_EPSILON_F32 || scale.y <= MATH_EPSILON_F32 || scale.z <= MATH_EPSILON_F32) { return false; }
    if (vec3_dot(vec3_cross(x, y), z) < MATH_ZERO_F32) { scale.x = -scale.x; }
    x = vec3_scale(x, MATH_ONE_F32 / scale.x);
    y = vec3_scale(y, MATH_ONE_F32 / scale.y);
    z = vec3_scale(z, MATH_ONE_F32 / scale.z);
    if (fabsf(vec3_dot(x, y)) > MATH_EPSILON_F32 || fabsf(vec3_dot(x, z)) > MATH_EPSILON_F32 ||
        fabsf(vec3_dot(y, z)) > MATH_EPSILON_F32) { return false; }
    *out_transform = transform3d_create(vec3_create(matrix.m[MAT4_IDX_12], matrix.m[MAT4_IDX_13], matrix.m[MAT4_IDX_14]),
        rotation_from_basis(x, y, z), scale);
    return true;
}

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
