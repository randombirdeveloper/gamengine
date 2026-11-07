#ifndef HOST_HOST_DEFS_H
#define HOST_HOST_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define HOST_ABI_VERSION_MAJOR 2u
#define HOST_ABI_VERSION_MINOR 0u
#define HOST_ABI_VERSION_PATCH 0u
#define HOST_ABI_VERSION 20000u

#define HOST_LOG_LEVEL_DEBUG 0
#define HOST_LOG_LEVEL_INFO 1
#define HOST_LOG_LEVEL_WARN 2
#define HOST_LOG_LEVEL_ERROR 3

typedef enum HostPlayState {
    HOST_PLAY_STOPPED = 0,
    HOST_PLAY_PLAYING = 1,
    HOST_PLAY_PAUSED = 2
} HostPlayState;

typedef struct HostMetrics {
    uint64_t tick_count;
    uint64_t frame_arena_used_bytes;
    uint64_t frame_arena_capacity_bytes;
    uint32_t active_entity_count;
    uint32_t physics_body_count;
    float last_delta_time;
    float fps;
} HostMetrics;

typedef enum HostInputEventKind {
    HOST_INPUT_EVENT_NONE = 0,
    HOST_INPUT_EVENT_KEY_DOWN = 1,
    HOST_INPUT_EVENT_KEY_UP = 2,
    HOST_INPUT_EVENT_MOUSE_MOVE = 3,
    HOST_INPUT_EVENT_MOUSE_BUTTON_DOWN = 4,
    HOST_INPUT_EVENT_MOUSE_BUTTON_UP = 5,
    HOST_INPUT_EVENT_MOUSE_WHEEL = 6
} HostInputEventKind;

typedef struct HostInputEvent {
    uint32_t kind;
    uint32_t scancode;
    uint32_t mouse_button;
    float mouse_x;
    float mouse_y;
    float wheel_delta;
    uint32_t modifiers;
} HostInputEvent;

typedef struct HostPickResult {
    uint64_t hit_entity;
    float hit_x;
    float hit_y;
    float hit_z;
    float distance;
    bool has_hit;
} HostPickResult;

#define HOST_CHANGE_NONE 0x00000000ULL
#define HOST_CHANGE_SCENE 0x00000001ULL
#define HOST_CHANGE_ENTITY 0x00000002ULL
#define HOST_CHANGE_COMPONENT 0x00000004ULL
#define HOST_CHANGE_SELECTION 0x00000008ULL
#define HOST_CHANGE_PLAY_STATE 0x00000010ULL

#define HOST_MAX_ERROR_LEN 256u
#define HOST_LOG_MSG_MAX 1024u
#define HOST_PROJECT_PATH_MAX 512u
#define HOST_DEFAULT_WIDTH 1280u
#define HOST_DEFAULT_HEIGHT 720u
#define HOST_DEFAULT_FIXED_DT_SEC 0.016666667f
#define HOST_MAX_DT_SEC 0.05f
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
#define HOST_REFL_FIELD_BODY_TYPE "type"
#define HOST_REFL_FIELD_MASS "mass"
#define HOST_REFL_FIELD_GRAVITY_SCALE "gravity_scale"
#define HOST_REFL_FIELD_LINEAR_VEL "linear_velocity"
#define HOST_REFL_FIELD_IS_PLAYER "is_player"
#define HOST_REFL_FIELD_IS_ENEMY "is_enemy"
#define HOST_REFL_FIELD_HALF_EXTENTS "half_extents"
#define HOST_REFL_FIELD_RADIUS "radius"
#define HOST_REFL_FIELD_IS_TRIGGER "is_trigger"
#define HOST_ENTITIES_MAX_CAPACITY 4096u
#define HOST_ENTITY_SHIFT_GEN 32U
#define HOST_ENTITY_MASK_U32 0xFFFFFFFFULL
#define HOST_SCRATCH_COMP_BUFFER_MAX 512u
#define HOST_TIME_FAILURE 0
#define HOST_NSEC_PER_SEC 1000000000ULL

#define HOST_COLOR_BG_SCENE 0xFF1E1E1EU
#define HOST_COLOR_GRID_LINE 0xFF28282EU
#define HOST_COLOR_GRID_MAJOR 0xFF34343CU
#define HOST_COLOR_AXIS_X 0xFFE74C3CU
#define HOST_COLOR_AXIS_Y 0xFF2ECC71U
#define HOST_COLOR_ENTITY_DEFAULT 0xFF3498DBU
#define HOST_COLOR_ENTITY_BORDER 0xFFE2E8F0U
#define HOST_COLOR_ENTITY_LIGHT 0xFFF1C40FU
#define HOST_COLOR_BG_GAME 0xFF0F172AU
#define HOST_COLOR_ALPHA_MASK 0xFF000000U

#define HOST_KEY_DOWN 1u
#define HOST_KEY_UP 0u

#define HOST_PLAYER_MOVE_SPEED 220.0f
#define HOST_PLAYER_JUMP_SPEED 440.0f
#define HOST_JUMP_VEL_THRESHOLD 12.0f
#define HOST_PIXEL_GRAVITY_Y -680.0f
#define HOST_CAM_FOLLOW_LERP 0.15f
#define HOST_CAM_FOLLOW_DECAY_RATE 10.0f

#define HOST_GRID_SPACING 32u
#define HOST_GRID_MAJOR_MULT 4
#define HOST_MIN_GRID_STEP 4
#define HOST_MIN_VIEWPORT_DIM 64u
#define HOST_MAX_VIEWPORT_DIM 3840u
#define HOST_ZOOM_MIN 0.1f
#define HOST_ZOOM_MAX 10.0f
#define HOST_DEFAULT_ZOOM 1.0f
#define HOST_ENTITY_BOX_HALF 8
#define HOST_HALF_FACTOR 0.5f
#define HOST_PICK_RAY_Z 100.0f
#define HOST_PICK_RAY_DIR_Z -1.0f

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
