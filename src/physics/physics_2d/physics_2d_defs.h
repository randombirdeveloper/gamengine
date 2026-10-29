#ifndef PHYSICS_PHYSICS_2D_PHYSICS_2D_DEFS_H
#define PHYSICS_PHYSICS_2D_PHYSICS_2D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "math/math_defs.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "physics/common/physics_common_defs.h"

#define PHYSICS_2D_MAX_POLY_VERTS 8U
#define PHYSICS_2D_MIN_POLY_VERTS 3U
#define PHYSICS_2D_MAX_BODIES 256U
#define PHYSICS_2D_MAX_CONTACTS 512U
#define PHYSICS_2D_MAX_PAIRS 1024U
#define PHYSICS_2D_MAX_TRIGGERS 128U
#define PHYSICS_2D_MAX_GRID_CELLS 1024U
#define PHYSICS_2D_MAX_CELL_PROXIES 32U

#define PHYSICS_2D_DEFAULT_GRAVITY_Y -9.81f
#define PHYSICS_2D_DEFAULT_VELOCITY_ITERS 8U
#define PHYSICS_2D_DEFAULT_POSITION_ITERS 3U
#define PHYSICS_2D_DEFAULT_CELL_SIZE 2.0f
#define PHYSICS_2D_DEFAULT_FRICTION 0.2f
#define PHYSICS_2D_BAUMGARTE 0.2f
#define PHYSICS_2D_PENETRATION_SLOP 0.005f
#define PHYSICS_2D_MAX_PENETRATION_CORRECTION 0.2f
#define PHYSICS_2D_VELOCITY_SLOP 0.1f

#define PHYSICS_2D_U32_ZERO 0U
#define PHYSICS_2D_U32_ONE 1U
#define PHYSICS_2D_U32_TWO 2U
#define PHYSICS_2D_U32_THREE 3U
#define PHYSICS_2D_U32_FOUR 4U
#define PHYSICS_2D_U32_EIGHT 8U

#define PHYSICS_2D_IDX_ZERO 0U
#define PHYSICS_2D_IDX_ONE 1U
#define PHYSICS_2D_IDX_TWO 2U
#define PHYSICS_2D_IDX_THREE 3U

#define PHYSICS_2D_FLOAT_ZERO 0.0f
#define PHYSICS_2D_FLOAT_ONE 1.0f
#define PHYSICS_2D_FLOAT_HALF 0.5f
#define PHYSICS_2D_FLOAT_TWO 2.0f
#define PHYSICS_2D_FLOAT_HUGE 1e30f
#define PHYSICS_2D_EPSILON 1e-5f

#define PHYSICS_2D_ALIGN_DEFAULT 16U

typedef enum BodyType2D {
    BODY_TYPE_2D_STATIC = 0,
    BODY_TYPE_2D_KINEMATIC = 1,
    BODY_TYPE_2D_DYNAMIC = 2
} BodyType2D;

typedef enum ColliderShape2D {
    COLLIDER_SHAPE_2D_CIRCLE = 0,
    COLLIDER_SHAPE_2D_BOX = 1,
    COLLIDER_SHAPE_2D_POLYGON = 2
} ColliderShape2D;

typedef enum TriggerEventType2D {
    TRIGGER_EVENT_2D_ENTER = 0,
    TRIGGER_EVENT_2D_STAY = 1,
    TRIGGER_EVENT_2D_EXIT = 2
} TriggerEventType2D;

typedef struct ContactManifold2D {
    Vec2 normal;
    Vec2 points[PHYSICS_2D_U32_TWO];
    float penetrations[PHYSICS_2D_U32_TWO];
    float normal_impulses[PHYSICS_2D_U32_TWO];
    float tangent_impulses[PHYSICS_2D_U32_TWO];
    uint32_t point_count;
    uint32_t body_a;
    uint32_t body_b;
    EntityId entity_a;
    EntityId entity_b;
    float friction;
    float restitution;
} ContactManifold2D;

typedef struct TriggerEvent2D {
    EntityId entity_a;
    EntityId entity_b;
    TriggerEventType2D type;
} TriggerEvent2D;

#endif
