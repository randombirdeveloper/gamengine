#ifndef SCENE_SCENE_TEMPLATE_DEFS_H
#define SCENE_SCENE_TEMPLATE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define SCENE_TEMPLATE_MAX_ENTITIES ((size_t)8U)
#define SCENE_TEMPLATE_MAX_NAME_LEN ((size_t)32U)

#define SCENE_TEMPLATE_ZERO_U32 ((uint32_t)0U)
#define SCENE_TEMPLATE_ONE_U32 ((uint32_t)1U)

#define SCENE_TPL_F_ZERO (0.0f)
#define SCENE_TPL_F_ONE (1.0f)
#define SCENE_TPL_F_NEG_ONE (-1.0f)
#define SCENE_TPL_F_TWO (2.0f)
#define SCENE_TPL_F_THREE (3.0f)
#define SCENE_TPL_F_FIVE (5.0f)
#define SCENE_TPL_F_TEN (10.0f)
#define SCENE_TPL_F_NEG_TEN (-10.0f)
#define SCENE_TPL_F_TWENTY (20.0f)
#define SCENE_TPL_F_FIFTY (50.0f)

typedef enum SceneTemplateType {
    SCENE_TEMPLATE_EMPTY = 0,
    SCENE_TEMPLATE_2D_DUNGEON = 1,
    SCENE_TEMPLATE_2D_PLATFORMER = 2,
    SCENE_TEMPLATE_3D_SANDBOX = 3
} SceneTemplateType;

#endif
