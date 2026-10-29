#ifndef EDITOR_EDITOR_COMPONENT_MODAL_DEFS_H
#define EDITOR_EDITOR_COMPONENT_MODAL_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MODAL_MAX_COMPONENTS 10U
#define MODAL_NAME_MAX_LEN 32U
#define MODAL_CATEGORY_MAX_LEN 16U
#define MODAL_FILTER_MAX_LEN 32U

#define MODAL_WINDOW_WIDTH 220.0f
#define MODAL_WINDOW_HEIGHT 240.0f
#define MODAL_ITEM_HEIGHT 18.0f
#define MODAL_SEARCH_HEIGHT 20.0f

#define MODAL_COLOR_BG 0x252526U
#define MODAL_COLOR_HEADER 0x2D2D30U
#define MODAL_COLOR_BORDER 0x3E3E42U
#define MODAL_COLOR_SELECT 0x094771U
#define MODAL_COLOR_TEXT 0xCCCCCCU
#define MODAL_COLOR_CATEGORY 0x569CD6U

#define MODAL_ZERO_SZ ((size_t)0U)
#define MODAL_ONE_SZ ((size_t)1U)
#define MODAL_ZERO_U32 ((uint32_t)0U)
#define MODAL_ONE_U32 ((uint32_t)1U)

#define MODAL_NAME_TRANSFORM "Transform3D"
#define MODAL_NAME_COLLIDER2D "Collider2D"
#define MODAL_NAME_COLLIDER3D "Collider3D"
#define MODAL_NAME_RIGIDBODY "Rigidbody"
#define MODAL_NAME_SPRITE "SpriteRenderer"
#define MODAL_NAME_LIGHT2D "Light2D"
#define MODAL_NAME_LIGHT3D "Light3D"
#define MODAL_NAME_AUDIO "AudioSource"
#define MODAL_NAME_SCRIPT "ScriptComponent"
#define MODAL_NAME_CAMERA "CameraComponent"

#define MODAL_CAT_CORE "Core"
#define MODAL_CAT_PHYSICS "Physics"
#define MODAL_CAT_RENDERING "Rendering"
#define MODAL_CAT_AUDIO "Audio"
#define MODAL_CAT_LOGIC "Logic"

typedef enum EditorComponentTypeId {
    COMP_ID_TRANSFORM3D = 0,
    COMP_ID_COLLIDER2D = 1,
    COMP_ID_COLLIDER3D = 2,
    COMP_ID_RIGIDBODY = 3,
    COMP_ID_SPRITE_RENDERER = 4,
    COMP_ID_LIGHT2D = 5,
    COMP_ID_LIGHT3D = 6,
    COMP_ID_AUDIO_SOURCE = 7,
    COMP_ID_SCRIPT = 8,
    COMP_ID_CAMERA = 9
} EditorComponentTypeId;

typedef struct ComponentCatalogEntry {
    EditorComponentTypeId type_id;
    char name[MODAL_NAME_MAX_LEN];
    char category[MODAL_CATEGORY_MAX_LEN];
} ComponentCatalogEntry;

#endif
