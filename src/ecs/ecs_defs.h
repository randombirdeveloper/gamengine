#ifndef ECS_ECS_DEFS_H
#define ECS_ECS_DEFS_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "core/engine_result.h"
#include "memory/allocator.h"

#define ECS_INVALID_INDEX ((uint32_t)0xFFFFFFFFU)
#define ECS_INVALID_COMPONENT_TYPE_ID ((ComponentTypeId)ECS_INVALID_INDEX)
#define ENTITY_ID_INVALID ((EntityId){ ECS_INVALID_INDEX, 0U })
#define ECS_SPARSE_NONE ((uint32_t)0xFFFFFFFFU)
#define ECS_INITIAL_GENERATION ((uint32_t)1U)

#define ECS_PAGE_SHIFT (10U)
#define ECS_PAGE_SIZE (1024U)
#define ECS_PAGE_MASK (1023U)

#define ECS_MAX_COMPONENTS (128U)
#define ECS_INITIAL_ENTITY_CAPACITY (64U)
#define ECS_INITIAL_DENSE_CAPACITY (16U)
#define ECS_GROWTH_FACTOR (2U)

#define ECS_QUERY_MAX_INCLUDES (16U)
#define ECS_QUERY_MAX_EXCLUDES (16U)

typedef enum EcsPhase {
    ECS_PHASE_INPUT_TRANSLATE = 0,
    ECS_PHASE_FIXED_PRE_PHYSICS = 1,
    ECS_PHASE_FIXED_PHYSICS_STEP = 2,
    ECS_PHASE_FIXED_POST_PHYSICS = 3,
    ECS_PHASE_VARIABLE_GAMEPLAY = 4,
    ECS_PHASE_ANIMATION_AND_UI = 5,
    ECS_PHASE_TRANSFORM_PROPAGATION = 6,
    ECS_PHASE_RENDER_EXTRACTION = 7,
    ECS_PHASE_COUNT = 8
} EcsPhase;

#define ECS_CMD_SPAWN (1U)
#define ECS_CMD_DESPAWN (2U)
#define ECS_CMD_ATTACH (3U)
#define ECS_CMD_DETACH (4U)

#define ECS_MAX_SYSTEMS (64U)
#define ECS_CMD_BUFFER_INITIAL_CAPACITY (1024U)

#define ECS_ALIGN_U32 (_Alignof(uint32_t))
#define ECS_ALIGN_U8 (_Alignof(uint8_t))
#define ECS_ALIGN_PTR (_Alignof(void *))
#define ECS_ALIGN_ENTITY (_Alignof(EntityId))

#define ECS_FLAG_DEAD ((uint8_t)0U)
#define ECS_FLAG_ALIVE ((uint8_t)1U)

#define ECS_STEP_ONE ((uint32_t)1U)
#define ECS_COUNT_ZERO ((size_t)0U)

typedef uint32_t ComponentTypeId;

typedef struct EntityId {
    uint32_t index;
    uint32_t generation;
} EntityId;

typedef struct ComponentDescriptor {
    const char *name;
    size_t size;
    size_t alignment;
} ComponentDescriptor;

static inline bool entity_id_equal(EntityId a, EntityId b)
{
    return (a.index == b.index) && (a.generation == b.generation);
}

static inline bool entity_id_is_valid(EntityId e)
{
    return e.index != ECS_INVALID_INDEX;
}

#endif
