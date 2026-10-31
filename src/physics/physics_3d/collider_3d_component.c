#include "physics/physics_3d/collider_3d_component.h"
#include <string.h>

ENGINE_NODISCARD EngineResult rigidbody_3d_init(
    RigidBody3DComponent *body,
    BodyType3D type,
    float mass)
{
    if (body == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(body, (int)PHYSICS_3D_U32_ZERO, sizeof(RigidBody3DComponent));
    body->type = type;
    if (type == BODY_TYPE_3D_DYNAMIC && mass > PHYSICS_3D_FLOAT_ZERO) {
        body->mass = mass;
        body->inv_mass = PHYSICS_3D_FLOAT_ONE / mass;
        body->use_gravity = true;
    } else {
        body->mass = PHYSICS_3D_FLOAT_ZERO;
        body->inv_mass = PHYSICS_3D_FLOAT_ZERO;
        body->use_gravity = false;
    }
    body->linear_damping = PHYSICS_3D_DEFAULT_LINEAR_DAMPING;
    body->angular_damping = PHYSICS_3D_DEFAULT_ANGULAR_DAMPING;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult rigidbody_3d_apply_force(
    RigidBody3DComponent *body,
    Vec3 force)
{
    if (body == NULL || body->type != BODY_TYPE_3D_DYNAMIC) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    body->force_accumulator = vec3_add(body->force_accumulator, force);
    body->is_sleeping = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult rigidbody_3d_apply_impulse(
    RigidBody3DComponent *body,
    Vec3 impulse)
{
    if (body == NULL || body->type != BODY_TYPE_3D_DYNAMIC) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    body->linear_velocity = vec3_add(body->linear_velocity, vec3_scale(impulse, body->inv_mass));
    body->is_sleeping = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_3d_init_sphere(
    Collider3DComponent *col,
    float radius)
{
    if (col == NULL || radius <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(col, (int)PHYSICS_3D_U32_ZERO, sizeof(Collider3DComponent));
    col->shape = COLLIDER_SHAPE_3D_SPHERE;
    col->radius = radius;
    col->friction = PHYSICS_3D_DEFAULT_FRICTION;
    col->restitution = PHYSICS_3D_DEFAULT_RESTITUTION;
    col->layer_mask = PHYSICS_LAYER_ALL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_3d_init_box(
    Collider3DComponent *col,
    Vec3 half_extents)
{
    if (col == NULL || half_extents.x <= PHYSICS_3D_FLOAT_ZERO ||
        half_extents.y <= PHYSICS_3D_FLOAT_ZERO || half_extents.z <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(col, (int)PHYSICS_3D_U32_ZERO, sizeof(Collider3DComponent));
    col->shape = COLLIDER_SHAPE_3D_BOX;
    col->half_extents = half_extents;
    col->friction = PHYSICS_3D_DEFAULT_FRICTION;
    col->restitution = PHYSICS_3D_DEFAULT_RESTITUTION;
    col->layer_mask = PHYSICS_LAYER_ALL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_3d_init_capsule(
    Collider3DComponent *col,
    float radius,
    float height)
{
    if (col == NULL || radius <= PHYSICS_3D_FLOAT_ZERO || height <= PHYSICS_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(col, (int)PHYSICS_3D_U32_ZERO, sizeof(Collider3DComponent));
    col->shape = COLLIDER_SHAPE_3D_CAPSULE;
    col->radius = radius;
    col->height = height;
    col->friction = PHYSICS_3D_DEFAULT_FRICTION;
    col->restitution = PHYSICS_3D_DEFAULT_RESTITUTION;
    col->layer_mask = PHYSICS_LAYER_ALL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_3d_update_bounds(
    Collider3DComponent *col,
    const Transform3D *transform)
{
    if (col == NULL || transform == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Vec3 center = transform3d_transform_point(transform, col->center_offset);

    if (col->shape == COLLIDER_SHAPE_3D_SPHERE) {
        Vec3 r = vec3_create(col->radius, col->radius, col->radius);
        col->cached_world_bounds = aabb3_create(vec3_sub(center, r), vec3_add(center, r));
    } else if (col->shape == COLLIDER_SHAPE_3D_BOX) {
        Mat4 mat = transform3d_to_mat4(transform);
        AABB3 local_box = aabb3_create(vec3_sub(col->center_offset, col->half_extents), vec3_add(col->center_offset, col->half_extents));
        col->cached_world_bounds = aabb3_transform(local_box, mat);
    } else {
        float half_h = col->height * PHYSICS_3D_FLOAT_HALF + col->radius;
        Vec3 ext = vec3_create(col->radius, half_h, col->radius);
        col->cached_world_bounds = aabb3_create(vec3_sub(center, ext), vec3_add(center, ext));
    }
    return ENGINE_RESULT_OK;
}
