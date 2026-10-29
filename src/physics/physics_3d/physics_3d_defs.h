#ifndef PHYSICS_PHYSICS_3D_PHYSICS_3D_DEFS_H
#define PHYSICS_PHYSICS_3D_PHYSICS_3D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ecs/ecs_defs.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/math_defs.h"
#include "math/ray3.h"
#include "math/vec3.h"
#include "physics/common/physics_common_defs.h"

#define PHYSICS_3D_MAX_BODIES (256U)
#define PHYSICS_3D_MAX_COLLIDERS (256U)
#define PHYSICS_3D_MAX_CONTACTS (512U)
#define PHYSICS_3D_MAX_PAIRS (1024U)
#define PHYSICS_3D_MAX_TRIGGERS (128U)
#define PHYSICS_3D_MAX_BVH_NODES (512U)
#define PHYSICS_3D_BVH_STACK_CAPACITY (64U)

#define PHYSICS_3D_DEFAULT_GRAVITY_Y (-9.81f)
#define PHYSICS_3D_DEFAULT_VELOCITY_ITERS (8U)
#define PHYSICS_3D_DEFAULT_POSITION_ITERS (3U)
#define PHYSICS_3D_DEFAULT_FRICTION (0.3f)
#define PHYSICS_3D_DEFAULT_RESTITUTION (0.0f)
#define PHYSICS_3D_DEFAULT_LINEAR_DAMPING (0.05f)
#define PHYSICS_3D_DEFAULT_ANGULAR_DAMPING (0.05f)
#define PHYSICS_3D_BAUMGARTE (0.2f)
#define PHYSICS_3D_PENETRATION_SLOP (0.005f)
#define PHYSICS_3D_MAX_PENETRATION_CORRECTION (0.2f)
#define PHYSICS_3D_VELOCITY_SLOP (0.1f)

#define PHYSICS_3D_U32_ZERO (0U)
#define PHYSICS_3D_U32_ONE (1U)
#define PHYSICS_3D_U32_TWO (2U)
#define PHYSICS_3D_U32_THREE (3U)
#define PHYSICS_3D_U32_FOUR (4U)
#define PHYSICS_3D_U32_EIGHT (8U)

#define PHYSICS_3D_INDEX_INVALID (0xFFFFFFFFU)

#define PHYSICS_3D_FLOAT_ZERO (0.0f)
#define PHYSICS_3D_FLOAT_ONE (1.0f)
#define PHYSICS_3D_FLOAT_NEG_ONE (-1.0f)
#define PHYSICS_3D_FLOAT_HALF (0.5f)
#define PHYSICS_3D_FLOAT_TWO (2.0f)
#define PHYSICS_3D_FLOAT_HUGE (1e30f)
#define PHYSICS_3D_EPSILON (1e-5f)

#define PHYSICS_3D_ALIGN_DEFAULT (16U)

typedef enum BodyType3D {
    BODY_TYPE_3D_STATIC = 0,
    BODY_TYPE_3D_KINEMATIC = 1,
    BODY_TYPE_3D_DYNAMIC = 2
} BodyType3D;

typedef enum ColliderShape3D {
    COLLIDER_SHAPE_3D_SPHERE = 0,
    COLLIDER_SHAPE_3D_BOX = 1,
    COLLIDER_SHAPE_3D_CAPSULE = 2
} ColliderShape3D;

typedef struct ContactManifold3D {
    Vec3 normal;
    Vec3 point;
    float penetration;
    float normal_impulse;
    float tangent_impulse[PHYSICS_3D_U32_TWO];
    uint32_t body_a;
    uint32_t body_b;
    EntityId entity_a;
    EntityId entity_b;
    float friction;
    float restitution;
    bool is_trigger;
} ContactManifold3D;

typedef struct CollisionPair3D {
    uint32_t collider_a;
    uint32_t collider_b;
} CollisionPair3D;

#endif
