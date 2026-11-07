#include "physics/physics_3d/solver_3d.h"
#include <math.h>

ENGINE_NODISCARD EngineResult solver_3d_resolve_velocities(
    ContactManifold3D *manifolds,
    uint32_t count,
    RigidBody3DComponent *bodies,
    uint32_t iterations)
{
    if ((manifolds == NULL && count > PHYSICS_3D_U32_ZERO) || (bodies == NULL && count > PHYSICS_3D_U32_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t iters = iterations > PHYSICS_3D_U32_ZERO ? iterations : PHYSICS_3D_DEFAULT_VELOCITY_ITERS;

    for (uint32_t it = PHYSICS_3D_U32_ZERO; it < iters; it += PHYSICS_3D_U32_ONE) {
        for (uint32_t i = PHYSICS_3D_U32_ZERO; i < count; i += PHYSICS_3D_U32_ONE) {
            ContactManifold3D *m = &manifolds[i];
            if (m->is_trigger || m->penetration <= PHYSICS_3D_FLOAT_ZERO) {
                continue;
            }
            RigidBody3DComponent *ba = &bodies[m->body_a];
            RigidBody3DComponent *bb = &bodies[m->body_b];
            float inv_mass_sum = ba->inv_mass + bb->inv_mass;
            if (inv_mass_sum <= PHYSICS_3D_FLOAT_ZERO) {
                continue;
            }

            Vec3 rel_vel = vec3_sub(bb->linear_velocity, ba->linear_velocity);
            float vel_along_normal = vec3_dot(rel_vel, m->normal);
            if (vel_along_normal > PHYSICS_3D_FLOAT_ZERO) {
                continue;
            }

            float e = vel_along_normal < -PHYSICS_3D_VELOCITY_SLOP ? m->restitution : PHYSICS_3D_FLOAT_ZERO;
            float impulse_mag = -(PHYSICS_3D_FLOAT_ONE + e) * vel_along_normal / inv_mass_sum;
            Vec3 impulse = vec3_scale(m->normal, impulse_mag);

            ba->linear_velocity = vec3_sub(ba->linear_velocity, vec3_scale(impulse, ba->inv_mass));
            bb->linear_velocity = vec3_add(bb->linear_velocity, vec3_scale(impulse, bb->inv_mass));

            rel_vel = vec3_sub(bb->linear_velocity, ba->linear_velocity);
            Vec3 tangent_vel = vec3_sub(rel_vel, vec3_scale(m->normal, vec3_dot(rel_vel, m->normal)));
            float tangent_speed = vec3_length(tangent_vel);
            if (tangent_speed > PHYSICS_3D_EPSILON) {
                Vec3 tangent_dir = vec3_scale(tangent_vel, PHYSICS_3D_FLOAT_ONE / tangent_speed);
                float f_impulse_mag = -tangent_speed / inv_mass_sum;
                float max_f = impulse_mag * m->friction;
                if (f_impulse_mag < -max_f) f_impulse_mag = -max_f;
                if (f_impulse_mag > max_f) f_impulse_mag = max_f;

                Vec3 f_impulse = vec3_scale(tangent_dir, f_impulse_mag);
                ba->linear_velocity = vec3_sub(ba->linear_velocity, vec3_scale(f_impulse, ba->inv_mass));
                bb->linear_velocity = vec3_add(bb->linear_velocity, vec3_scale(f_impulse, bb->inv_mass));
                Vec3 torque_dir = vec3_cross(m->normal, tangent_dir);
                ba->angular_velocity = vec3_sub(ba->angular_velocity, vec3_scale(torque_dir, f_impulse_mag * ba->inv_mass * PHYSICS_3D_FLOAT_HALF));
                bb->angular_velocity = vec3_add(bb->angular_velocity, vec3_scale(torque_dir, f_impulse_mag * bb->inv_mass * PHYSICS_3D_FLOAT_HALF));
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult solver_3d_resolve_positions(
    ContactManifold3D *manifolds,
    uint32_t count,
    const RigidBody3DComponent *bodies,
    Transform3D *transforms,
    uint32_t iterations)
{
    if ((manifolds == NULL && count > PHYSICS_3D_U32_ZERO) ||
        (bodies == NULL && count > PHYSICS_3D_U32_ZERO) ||
        (transforms == NULL && count > PHYSICS_3D_U32_ZERO)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t iters = iterations > PHYSICS_3D_U32_ZERO ? iterations : PHYSICS_3D_DEFAULT_POSITION_ITERS;

    for (uint32_t it = PHYSICS_3D_U32_ZERO; it < iters; it += PHYSICS_3D_U32_ONE) {
        for (uint32_t i = PHYSICS_3D_U32_ZERO; i < count; i += PHYSICS_3D_U32_ONE) {
            const ContactManifold3D *m = &manifolds[i];
            if (m->is_trigger || m->penetration <= PHYSICS_3D_PENETRATION_SLOP) {
                continue;
            }
            const RigidBody3DComponent *ba = &bodies[m->body_a];
            const RigidBody3DComponent *bb = &bodies[m->body_b];
            float inv_mass_sum = ba->inv_mass + bb->inv_mass;
            if (inv_mass_sum <= PHYSICS_3D_FLOAT_ZERO) {
                continue;
            }

            float pen_excess = m->penetration - PHYSICS_3D_PENETRATION_SLOP;
            float correction_mag = pen_excess > PHYSICS_3D_MAX_PENETRATION_CORRECTION ?
                                   PHYSICS_3D_MAX_PENETRATION_CORRECTION : pen_excess;
            correction_mag = (correction_mag * PHYSICS_3D_BAUMGARTE) / inv_mass_sum;
            Vec3 correction = vec3_scale(m->normal, correction_mag);

            Transform3D *ta = &transforms[m->body_a];
            Transform3D *tb = &transforms[m->body_b];

            ta->position = vec3_sub(ta->position, vec3_scale(correction, ba->inv_mass));
            tb->position = vec3_add(tb->position, vec3_scale(correction, bb->inv_mass));
        }
    }
    return ENGINE_RESULT_OK;
}
