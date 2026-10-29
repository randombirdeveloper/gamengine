#ifndef PHYSICS_PHYSICS_3D_NARROWPHASE_3D_H
#define PHYSICS_PHYSICS_3D_NARROWPHASE_3D_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/ray3.h"
#include "math/transform3d.h"
#include "physics/common/physics_common_defs.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "physics/physics_3d/physics_3d_defs.h"

ENGINE_NODISCARD EngineResult narrowphase_3d_sphere_vs_sphere(
    Vec3 center_a,
    float radius_a,
    Vec3 center_b,
    float radius_b,
    ContactManifold3D *out_manifold);

ENGINE_NODISCARD EngineResult narrowphase_3d_sphere_vs_box(
    Vec3 sphere_center,
    float radius,
    Vec3 box_center,
    Vec3 box_half_ext,
    ContactManifold3D *out_manifold);

ENGINE_NODISCARD EngineResult narrowphase_3d_box_vs_box(
    Vec3 center_a,
    Vec3 half_ext_a,
    Vec3 center_b,
    Vec3 half_ext_b,
    ContactManifold3D *out_manifold);

ENGINE_NODISCARD EngineResult narrowphase_3d_raycast_sphere(
    Ray3 ray,
    Vec3 center,
    float radius,
    float max_dist,
    PhysicsRayHit3D *out_hit);

ENGINE_NODISCARD EngineResult narrowphase_3d_raycast_box(
    Ray3 ray,
    Vec3 center,
    Vec3 half_ext,
    float max_dist,
    PhysicsRayHit3D *out_hit);

ENGINE_NODISCARD EngineResult narrowphase_3d_collide(
    const Collider3DComponent *col_a,
    const Transform3D *trans_a,
    const Collider3DComponent *col_b,
    const Transform3D *trans_b,
    ContactManifold3D *out_manifold);

#endif
