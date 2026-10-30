#ifndef GAMEPLAY_GAMEPLAY_API_DEFS_H
#define GAMEPLAY_GAMEPLAY_API_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "ecs/ecs_defs.h"
#include "math/vec3.h"

#define GAMEPLAY_API_U32_ZERO ((uint32_t)0U)
#define GAMEPLAY_API_U32_ONE ((uint32_t)1U)
#define GAMEPLAY_API_U64_ZERO ((uint64_t)0ULL)
#define GAMEPLAY_API_SIZE_ZERO ((size_t)0U)

#define GAMEPLAY_API_FLOAT_ZERO ((float)0.0f)
#define GAMEPLAY_API_FLOAT_ONE ((float)1.0f)

#define GAMEPLAY_API_MAX_RAYCAST_DISTANCE ((float)1000.0f)
#define GAMEPLAY_API_DEFAULT_COLLISION_RADIUS ((float)0.5f)

typedef struct GameplayRaycastResult {
    bool has_hit;
    EntityId entity;
    Vec3 hit_point;
    float distance;
} GameplayRaycastResult;

#endif
