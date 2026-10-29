#ifndef PHYSICS_PHYSICS_2D_NARROWPHASE_2D_H
#define PHYSICS_PHYSICS_2D_NARROWPHASE_2D_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "physics/common/raycast_hit.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_2d/physics_2d_defs.h"

ENGINE_NODISCARD EngineResult narrowphase_2d_collide(
    const Collider2DComponent *shape_a,
    Vec2 pos_a,
    float rot_a,
    const Collider2DComponent *shape_b,
    Vec2 pos_b,
    float rot_b,
    ContactManifold2D *out_manifold,
    bool *out_has_contact);

ENGINE_NODISCARD EngineResult narrowphase_2d_raycast(
    const Collider2DComponent *collider,
    Vec2 pos,
    float rot,
    Ray3 ray,
    float max_dist,
    PhysicsRayHit3D *out_hit);

#endif
