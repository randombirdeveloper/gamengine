#ifndef PHYSICS_PHYSICS_2D_SOLVER_2D_H
#define PHYSICS_PHYSICS_2D_SOLVER_2D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_2d/physics_2d_defs.h"

ENGINE_NODISCARD EngineResult solver_2d_solve_velocities(
    RigidBody2DComponent *bodies,
    uint32_t body_count,
    ContactManifold2D *contacts,
    uint32_t contact_count,
    float dt,
    uint32_t iterations);

ENGINE_NODISCARD EngineResult solver_2d_solve_positions(
    RigidBody2DComponent *bodies,
    uint32_t body_count,
    ContactManifold2D *contacts,
    uint32_t contact_count,
    uint32_t iterations);

#endif
