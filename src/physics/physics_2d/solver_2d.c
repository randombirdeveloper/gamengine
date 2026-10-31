#include "physics/physics_2d/solver_2d.h"
#include <math.h>

static Vec2 solver_relative_vel(
    const RigidBody2DComponent *b_a,
    const RigidBody2DComponent *b_b,
    Vec2 r_a,
    Vec2 r_b)
{
    Vec2 v_a = vec2_create(
        b_a->linear_velocity.x - (b_a->angular_velocity * r_a.y),
        b_a->linear_velocity.y + (b_a->angular_velocity * r_a.x));
    Vec2 v_b = vec2_create(
        b_b->linear_velocity.x - (b_b->angular_velocity * r_b.y),
        b_b->linear_velocity.y + (b_b->angular_velocity * r_b.x));
    return vec2_sub(v_b, v_a);
}

ENGINE_NODISCARD EngineResult solver_2d_solve_velocities(
    RigidBody2DComponent *bodies,
    uint32_t body_count,
    ContactManifold2D *contacts,
    uint32_t contact_count,
    float dt,
    uint32_t iterations)
{
    if (bodies == NULL || contacts == NULL || dt <= PHYSICS_2D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    float inv_dt = PHYSICS_2D_FLOAT_ONE / dt;

    for (uint32_t it = PHYSICS_2D_U32_ZERO; it < iterations; ++it) {
        for (uint32_t c = PHYSICS_2D_U32_ZERO; c < contact_count; ++c) {
            ContactManifold2D *m = &contacts[c];
            if (m->body_a >= body_count || m->body_b >= body_count) continue;

            RigidBody2DComponent *b_a = &bodies[m->body_a];
            RigidBody2DComponent *b_b = &bodies[m->body_b];
            if (b_a->type != BODY_TYPE_2D_DYNAMIC && b_b->type != BODY_TYPE_2D_DYNAMIC) {
                continue;
            }

            Vec2 n = m->normal;
            Vec2 t = vec2_create(-n.y, n.x);

            for (uint32_t p = PHYSICS_2D_U32_ZERO; p < m->point_count; ++p) {
                Vec2 pt = m->points[p];
                Vec2 r_a = vec2_sub(pt, b_a->position);
                Vec2 r_b = vec2_sub(pt, b_b->position);

                float rn_a = (r_a.x * n.y) - (r_a.y * n.x);
                float rn_b = (r_b.x * n.y) - (r_b.y * n.x);
                float k_normal = b_a->inv_mass + b_b->inv_mass +
                    (rn_a * rn_a * b_a->inv_inertia) +
                    (rn_b * rn_b * b_b->inv_inertia);

                if (k_normal <= PHYSICS_2D_EPSILON) continue;

                Vec2 rv = solver_relative_vel(b_a, b_b, r_a, r_b);
                float vn = vec2_dot(rv, n);

                float bias = PHYSICS_2D_FLOAT_ZERO;
                if (it == PHYSICS_2D_U32_ZERO) {
                    float pen = m->penetrations[p] - PHYSICS_2D_PENETRATION_SLOP;
                    if (pen > PHYSICS_2D_FLOAT_ZERO) {
                        bias = (PHYSICS_2D_BAUMGARTE * inv_dt) * pen;
                    }
                    if (vn < -PHYSICS_2D_VELOCITY_SLOP) {
                        bias += -m->restitution * vn;
                    }
                }

                float d_imp_n = -(vn - bias) / k_normal;
                float old_imp_n = m->normal_impulses[p];
                float new_imp_n = fmaxf(old_imp_n + d_imp_n, PHYSICS_2D_FLOAT_ZERO);
                d_imp_n = new_imp_n - old_imp_n;
                m->normal_impulses[p] = new_imp_n;

                Vec2 p_n = vec2_scale(n, d_imp_n);
                rigidbody_2d_apply_impulse(b_a, vec2_scale(p_n, -PHYSICS_2D_FLOAT_ONE), r_a);
                rigidbody_2d_apply_impulse(b_b, p_n, r_b);

                float rt_a = (r_a.x * t.y) - (r_a.y * t.x);
                float rt_b = (r_b.x * t.y) - (r_b.y * t.x);
                float k_tangent = b_a->inv_mass + b_b->inv_mass +
                    (rt_a * rt_a * b_a->inv_inertia) +
                    (rt_b * rt_b * b_b->inv_inertia);

                if (k_tangent <= PHYSICS_2D_EPSILON) continue;

                rv = solver_relative_vel(b_a, b_b, r_a, r_b);
                float vt = vec2_dot(rv, t);
                float d_imp_t = -vt / k_tangent;
                float max_f = m->friction * new_imp_n;
                float old_imp_t = m->tangent_impulses[p];
                float new_imp_t = fminf(fmaxf(old_imp_t + d_imp_t, -max_f), max_f);
                d_imp_t = new_imp_t - old_imp_t;
                m->tangent_impulses[p] = new_imp_t;

                Vec2 p_t = vec2_scale(t, d_imp_t);
                rigidbody_2d_apply_impulse(b_a, vec2_scale(p_t, -PHYSICS_2D_FLOAT_ONE), r_a);
                rigidbody_2d_apply_impulse(b_b, p_t, r_b);
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult solver_2d_solve_positions(
    RigidBody2DComponent *bodies,
    uint32_t body_count,
    ContactManifold2D *contacts,
    uint32_t contact_count,
    uint32_t iterations)
{
    if (bodies == NULL || contacts == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (uint32_t it = PHYSICS_2D_U32_ZERO; it < iterations; ++it) {
        for (uint32_t c = PHYSICS_2D_U32_ZERO; c < contact_count; ++c) {
            ContactManifold2D *m = &contacts[c];
            if (m->body_a >= body_count || m->body_b >= body_count) continue;

            RigidBody2DComponent *b_a = &bodies[m->body_a];
            RigidBody2DComponent *b_b = &bodies[m->body_b];
            if (b_a->type != BODY_TYPE_2D_DYNAMIC && b_b->type != BODY_TYPE_2D_DYNAMIC) {
                continue;
            }

            float total_mass = b_a->inv_mass + b_b->inv_mass;
            if (total_mass <= PHYSICS_2D_EPSILON) continue;

            Vec2 n = m->normal;
            for (uint32_t p = PHYSICS_2D_U32_ZERO; p < m->point_count; ++p) {
                float pen = m->penetrations[p] - PHYSICS_2D_PENETRATION_SLOP;
                if (pen <= PHYSICS_2D_FLOAT_ZERO) continue;

                float corr = fminf(pen, PHYSICS_2D_MAX_PENETRATION_CORRECTION) / total_mass;
                Vec2 move_a = vec2_scale(n, -corr * b_a->inv_mass);
                Vec2 move_b = vec2_scale(n, corr * b_b->inv_mass);

                if (b_a->type == BODY_TYPE_2D_DYNAMIC) {
                    b_a->position = vec2_add(b_a->position, move_a);
                }
                if (b_b->type == BODY_TYPE_2D_DYNAMIC) {
                    b_b->position = vec2_add(b_b->position, move_b);
                }
                m->penetrations[p] -= corr * total_mass;
            }
        }
    }
    return ENGINE_RESULT_OK;
}
