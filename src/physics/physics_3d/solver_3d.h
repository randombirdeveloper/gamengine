#ifndef PHYSICS_PHYSICS_3D_SOLVER_3D_H
#define PHYSICS_PHYSICS_3D_SOLVER_3D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/transform3d.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "physics/physics_3d/physics_3d_defs.h"

ENGINE_NODISCARD EngineResult solver_3d_resolve_velocities(
    ContactManifold3D *manifolds,
    uint32_t count,
    RigidBody3DComponent *bodies,
    uint32_t iterations);

ENGINE_NODISCARD EngineResult solver_3d_resolve_positions(
    ContactManifold3D *manifolds,
    uint32_t count,
    const RigidBody3DComponent *bodies,
    Transform3D *transforms,
    uint32_t iterations);

#endif
