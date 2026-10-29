#ifndef PHYSICS_COMMON_PHYSICS_COMMON_DEFS_H
#define PHYSICS_COMMON_PHYSICS_COMMON_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "ecs/ecs_defs.h"
#include "math/math_defs.h"
#include "math/vec3.h"

#define PHYSICS_MAX_LAYERS 32U
#define PHYSICS_MAX_LAYER_NAME 32U
#define PHYSICS_LAYER_ALL 0xFFFFFFFFU
#define PHYSICS_LAYER_NONE 0U

#define PHYSICS_U32_ZERO 0U
#define PHYSICS_U32_ONE 1U
#define PHYSICS_FLOAT_ZERO 0.0f
#define PHYSICS_FLOAT_ONE 1.0f
#define PHYSICS_CHAR_NULL_TERMINATOR '\0'

#define PHYSICS_CONFIG_LAYERS_SECTION "physics.layers"
#define PHYSICS_CONFIG_LAYER_NAMES_KEY "layer_names"
#define PHYSICS_CONFIG_LAYERS_PATH "physics.layers.layer_names"

typedef uint32_t CollisionMask;

typedef struct CollisionLayer {
    char name[PHYSICS_MAX_LAYER_NAME];
    uint64_t name_hash;
    uint32_t index;
    CollisionMask mask;
} CollisionLayer;

typedef struct PhysicsRayHit3D {
    EntityId entity;
    Vec3 point;
    Vec3 normal;
    float distance;
    float fraction;
    uint32_t layer_index;
    bool is_trigger;
    bool has_hit;
} PhysicsRayHit3D;

#endif
