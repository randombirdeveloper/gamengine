#ifndef SCENE_SCENE_COMMANDS_DEFS_H
#define SCENE_SCENE_COMMANDS_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "ecs/ecs_defs.h"
#include "math/math_defs.h"

#define SCENE_CMD_MAX_NAME_LEN ((size_t)32U)
#define SCENE_CMD_ZERO_U32 ((uint32_t)0U)
#define SCENE_CMD_ONE_U32 ((uint32_t)1U)

typedef enum SceneCommandType {
    SCENE_COMMAND_SPAWN = 1,
    SCENE_COMMAND_DESPAWN = 2,
    SCENE_COMMAND_SET_TRANSFORM = 3,
    SCENE_COMMAND_REPARENT = 4
} SceneCommandType;

typedef struct SceneTransformPayload {
    EntityId entity;
    Transform3D old_transform;
    Transform3D new_transform;
} SceneTransformPayload;

typedef struct SceneReparentPayload {
    EntityId entity;
    EntityId old_parent;
    EntityId new_parent;
} SceneReparentPayload;

#endif
