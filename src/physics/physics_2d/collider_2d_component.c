#include "physics/physics_2d/collider_2d_component.h"
#include <math.h>
#include <string.h>

ENGINE_NODISCARD EngineResult rigidbody_2d_init(
    RigidBody2DComponent *body,
    BodyType2D type,
    float mass)
{
    if (body == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(body, (int)PHYSICS_2D_U32_ZERO, sizeof(RigidBody2DComponent));
    body->type = type;
    body->entity = ENTITY_ID_INVALID;
    body->gravity_scale = PHYSICS_2D_FLOAT_ONE;
    body->is_awake = true;

    if (type == BODY_TYPE_2D_DYNAMIC && mass > PHYSICS_2D_FLOAT_ZERO) {
        body->mass = mass;
        body->inv_mass = PHYSICS_2D_FLOAT_ONE / mass;
        body->inertia = mass * PHYSICS_2D_FLOAT_ONE;
        body->inv_inertia = PHYSICS_2D_FLOAT_ONE / body->inertia;
    } else {
        body->mass = PHYSICS_2D_FLOAT_ZERO;
        body->inv_mass = PHYSICS_2D_FLOAT_ZERO;
        body->inertia = PHYSICS_2D_FLOAT_ZERO;
        body->inv_inertia = PHYSICS_2D_FLOAT_ZERO;
    }
    return ENGINE_RESULT_OK;
}

void rigidbody_2d_apply_force(
    RigidBody2DComponent *body,
    Vec2 force)
{
    if (body == NULL || body->type != BODY_TYPE_2D_DYNAMIC) return;
    body->force = vec2_add(body->force, force);
}

void rigidbody_2d_apply_impulse(
    RigidBody2DComponent *body,
    Vec2 impulse,
    Vec2 contact_vector)
{
    if (body == NULL || body->type != BODY_TYPE_2D_DYNAMIC) return;
    body->linear_velocity = vec2_add(body->linear_velocity, vec2_scale(impulse, body->inv_mass));
    if (!body->fixed_rotation) {
        float torque_impulse = (contact_vector.x * impulse.y) - (contact_vector.y * impulse.x);
        body->angular_velocity += torque_impulse * body->inv_inertia;
    }
}

ENGINE_NODISCARD EngineResult collider_2d_create_circle(
    Collider2DComponent *comp,
    float radius,
    uint32_t layer,
    bool is_trigger)
{
    if (comp == NULL || radius <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PHYSICS_2D_U32_ZERO, sizeof(Collider2DComponent));
    comp->shape_type = COLLIDER_SHAPE_2D_CIRCLE;
    comp->radius = radius;
    comp->layer_index = layer;
    comp->is_trigger = is_trigger;
    comp->friction = PHYSICS_2D_DEFAULT_FRICTION;
    comp->restitution = PHYSICS_2D_FLOAT_ZERO;
    comp->density = PHYSICS_2D_FLOAT_ONE;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_2d_create_box(
    Collider2DComponent *comp,
    Vec2 half_extents,
    uint32_t layer,
    bool is_trigger)
{
    if (comp == NULL || half_extents.x <= PHYSICS_2D_FLOAT_ZERO || half_extents.y <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PHYSICS_2D_U32_ZERO, sizeof(Collider2DComponent));
    comp->shape_type = COLLIDER_SHAPE_2D_BOX;
    comp->half_extents = half_extents;
    comp->layer_index = layer;
    comp->is_trigger = is_trigger;
    comp->friction = PHYSICS_2D_DEFAULT_FRICTION;
    comp->restitution = PHYSICS_2D_FLOAT_ZERO;
    comp->density = PHYSICS_2D_FLOAT_ONE;
    comp->vertex_count = PHYSICS_2D_U32_FOUR;

    comp->vertices[PHYSICS_2D_IDX_ZERO] = vec2_create(-half_extents.x, -half_extents.y);
    comp->vertices[PHYSICS_2D_IDX_ONE] = vec2_create(half_extents.x, -half_extents.y);
    comp->vertices[PHYSICS_2D_IDX_TWO] = vec2_create(half_extents.x, half_extents.y);
    comp->vertices[PHYSICS_2D_IDX_THREE] = vec2_create(-half_extents.x, half_extents.y);

    comp->normals[PHYSICS_2D_IDX_ZERO] = vec2_create(PHYSICS_2D_FLOAT_ZERO, -PHYSICS_2D_FLOAT_ONE);
    comp->normals[PHYSICS_2D_IDX_ONE] = vec2_create(PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    comp->normals[PHYSICS_2D_IDX_TWO] = vec2_create(PHYSICS_2D_FLOAT_ZERO, PHYSICS_2D_FLOAT_ONE);
    comp->normals[PHYSICS_2D_IDX_THREE] = vec2_create(-PHYSICS_2D_FLOAT_ONE, PHYSICS_2D_FLOAT_ZERO);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_2d_create_polygon(
    Collider2DComponent *comp,
    const Vec2 *vertices,
    uint32_t count,
    uint32_t layer,
    bool is_trigger)
{
    if (comp == NULL || vertices == NULL || count < PHYSICS_2D_MIN_POLY_VERTS || count > PHYSICS_2D_MAX_POLY_VERTS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PHYSICS_2D_U32_ZERO, sizeof(Collider2DComponent));
    comp->shape_type = COLLIDER_SHAPE_2D_POLYGON;
    comp->vertex_count = count;
    comp->layer_index = layer;
    comp->is_trigger = is_trigger;
    comp->friction = PHYSICS_2D_DEFAULT_FRICTION;
    comp->density = PHYSICS_2D_FLOAT_ONE;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < count; ++i) {
        comp->vertices[i] = vertices[i];
    }
    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < count; ++i) {
        uint32_t next = (i + PHYSICS_2D_U32_ONE) % count;
        Vec2 edge = vec2_sub(comp->vertices[next], comp->vertices[i]);
        Vec2 n = vec2_create(edge.y, -edge.x);
        comp->normals[i] = vec2_normalize(n);
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult collider_2d_compute_aabb(
    const Collider2DComponent *comp,
    Vec2 pos,
    float rot,
    AABB3 *out_aabb)
{
    if (comp == NULL || out_aabb == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (comp->shape_type == COLLIDER_SHAPE_2D_CIRCLE) {
        Vec3 min_pt = vec3_create(pos.x + comp->offset.x - comp->radius,
                                  pos.y + comp->offset.y - comp->radius,
                                  PHYSICS_2D_FLOAT_ZERO);
        Vec3 max_pt = vec3_create(pos.x + comp->offset.x + comp->radius,
                                  pos.y + comp->offset.y + comp->radius,
                                  PHYSICS_2D_FLOAT_ZERO);
        *out_aabb = aabb3_create(min_pt, max_pt);
        return ENGINE_RESULT_OK;
    }

    float cos_r = cosf(rot);
    float sin_r = sinf(rot);
    float min_x = PHYSICS_2D_FLOAT_HUGE;
    float min_y = PHYSICS_2D_FLOAT_HUGE;
    float max_x = -PHYSICS_2D_FLOAT_HUGE;
    float max_y = -PHYSICS_2D_FLOAT_HUGE;

    for (uint32_t i = PHYSICS_2D_U32_ZERO; i < comp->vertex_count; ++i) {
        Vec2 v = comp->vertices[i];
        float rx = (v.x * cos_r) - (v.y * sin_r);
        float ry = (v.x * sin_r) + (v.y * cos_r);
        float wx = pos.x + comp->offset.x + rx;
        float wy = pos.y + comp->offset.y + ry;
        if (wx < min_x) min_x = wx;
        if (wy < min_y) min_y = wy;
        if (wx > max_x) max_x = wx;
        if (wy > max_y) max_y = wy;
    }
    Vec3 min_pt = vec3_create(min_x, min_y, PHYSICS_2D_FLOAT_ZERO);
    Vec3 max_pt = vec3_create(max_x, max_y, PHYSICS_2D_FLOAT_ZERO);
    *out_aabb = aabb3_create(min_pt, max_pt);
    return ENGINE_RESULT_OK;
}
