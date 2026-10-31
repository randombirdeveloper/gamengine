#ifndef HOST_HOST_DEFS_H
#define HOST_HOST_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define HOST_ABI_VERSION_MAJOR 1u
#define HOST_ABI_VERSION_MINOR 0u
#define HOST_ABI_VERSION_PATCH 0u
#define HOST_ABI_VERSION 10000u

#define HOST_LOG_LEVEL_DEBUG 0
#define HOST_LOG_LEVEL_INFO 1
#define HOST_LOG_LEVEL_WARN 2
#define HOST_LOG_LEVEL_ERROR 3

typedef enum HostPlayState {
    HOST_PLAY_STOPPED = 0,
    HOST_PLAY_PLAYING = 1,
    HOST_PLAY_PAUSED = 2
} HostPlayState;

#define HOST_MAX_ERROR_LEN 256u
#define HOST_LOG_MSG_MAX 1024u
#define HOST_PROJECT_PATH_MAX 512u
#define HOST_DEFAULT_WIDTH 1280u
#define HOST_DEFAULT_HEIGHT 720u
#define HOST_DEFAULT_FIXED_DT_SEC 0.016666667f
#define HOST_DEFAULT_SCENE_NAME "UntitledScene"
#define HOST_SCENE_VFS_URI_PREFIX "@scenes://"
#define HOST_URI_AUTOSAVE_SCENE "@scenes://editor_autosave.scene"
#define HOST_URI_MAIN_SCENE "@scenes://main.scene"
#define HOST_REFL_SCHEMA_VER 1u
#define HOST_REFL_NAME_TRANSFORM "Transform3D"
#define HOST_REFL_NAME_SPRITE "Sprite2DComponent"
#define HOST_REFL_NAME_CAMERA "CameraComponent"
#define HOST_REFL_NAME_RB2D "RigidBody2DComponent"
#define HOST_REFL_NAME_COL2D "Collider2DComponent"
#define HOST_REFL_NAME_RB3D "RigidBody3DComponent"
#define HOST_REFL_NAME_COL3D "Collider3DComponent"
#define HOST_REFL_FIELD_POSITION "position"
#define HOST_REFL_FIELD_ROTATION "rotation"
#define HOST_REFL_FIELD_SCALE "scale"
#define HOST_REFL_FIELD_SIZE "size"
#define HOST_REFL_FIELD_COLOR_TINT "color_tint"
#define HOST_REFL_FIELD_VISIBLE "visible"
#define HOST_REFL_FIELD_FOV "fov_y_degrees"
#define HOST_REFL_FIELD_ORTHO "ortho_size"
#define HOST_REFL_FIELD_MASS "mass"
#define HOST_REFL_FIELD_GRAVITY_SCALE "gravity_scale"
#define HOST_REFL_FIELD_HALF_EXTENTS "half_extents"
#define HOST_REFL_FIELD_RADIUS "radius"
#define HOST_REFL_FIELD_IS_TRIGGER "is_trigger"
#define HOST_ENTITIES_MAX_CAPACITY 4096u
#define HOST_ENTITY_SHIFT_GEN 32U
#define HOST_ENTITY_MASK_U32 0xFFFFFFFFULL
#define HOST_SCRATCH_COMP_BUFFER_MAX 512u

#define HOST_COLOR_BG_SCENE 0xFF1E1E1EU
#define HOST_COLOR_GRID_LINE 0xFF2A2A2AU
#define HOST_COLOR_AXIS_X 0xFFE74C3CU
#define HOST_COLOR_AXIS_Y 0xFF2ECC71U
#define HOST_COLOR_ENTITY_DEFAULT 0xFF3498DBU
#define HOST_COLOR_ENTITY_LIGHT 0xFFF1C40FU
#define HOST_COLOR_BG_GAME 0xFF0D0D11U
#define HOST_COLOR_ALPHA_MASK 0xFF000000U

#define HOST_KEY_DOWN 1u
#define HOST_KEY_UP 0u

#define HOST_GRID_SPACING 32u
#define HOST_MIN_VIEWPORT_DIM 64u
#define HOST_MAX_VIEWPORT_DIM 3840u
#define HOST_ZOOM_MIN 0.1f
#define HOST_ZOOM_MAX 10.0f
#define HOST_DEFAULT_ZOOM 1.0f
#define HOST_ENTITY_BOX_HALF 8
#define HOST_HALF_FACTOR 0.5f

#define HOST_U32_ZERO 0u
#define HOST_U32_ONE 1u
#define HOST_SZ_ZERO 0u
#define HOST_SZ_ONE 1u
#define HOST_U64_ZERO 0ULL
#define HOST_U64_ONE 1ULL
#define HOST_F32_ZERO 0.0f
#define HOST_F32_ONE 1.0f
#define HOST_MEMSET_ZERO 0
#define HOST_CHAR_NULL '\0'
#define HOST_CHAR_COLON ':'
#define HOST_CHAR_SPACE ' '
#define HOST_STR_EMPTY ""
#define HOST_COLOR_BYTE_MAX 255.0f
#define HOST_SHIFT_RED 16U
#define HOST_SHIFT_GREEN 8U

#define HOST_ERR_MSG_NONE "No error"
#define HOST_ERR_MSG_INVALID_ARG "Invalid argument"
#define HOST_ERR_MSG_OOM "Out of memory"
#define HOST_ERR_MSG_INIT_FAIL "Subsystem initialization failed"
#define HOST_ERR_MSG_NOT_FOUND "Resource not found"

#endif
