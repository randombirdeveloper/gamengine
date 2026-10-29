#ifndef EDITOR_EDITOR_CONTEXT_MENU_DEFS_H
#define EDITOR_EDITOR_CONTEXT_MENU_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define CONTEXT_MENU_MAX_ITEMS ((size_t)8U)
#define CONTEXT_MENU_NAME_MAX_LEN ((size_t)32U)
#define CONTEXT_MENU_ZERO_SZ ((size_t)0U)
#define CONTEXT_MENU_ONE_SZ ((size_t)1U)

#define CONTEXT_LABEL_MOV_SCRIPT "Create Movement Script"
#define CONTEXT_LABEL_ACT_SCRIPT "Create Action Script"
#define CONTEXT_LABEL_CAM_SCRIPT "Create Camera Script"
#define CONTEXT_LABEL_FOLDER "Create Folder"
#define CONTEXT_LABEL_SCENE "Create Scene"
#define CONTEXT_LABEL_DELETE "Delete"
#define CONTEXT_LABEL_RENAME "Rename"

#define TPL_FILENAME_MOV "player_movement.c"
#define TPL_FILENAME_ACT "action_trigger.c"
#define TPL_FILENAME_CAM "camera_follow.c"
#define TPL_FILENAME_FOLDER "new_folder"
#define TPL_FILENAME_SCENE "new_scene.scene"

typedef enum EditorContextActionId {
    CONTEXT_ACTION_NONE = 0,
    CONTEXT_ACTION_CREATE_MOV_SCRIPT = 1,
    CONTEXT_ACTION_CREATE_ACT_SCRIPT = 2,
    CONTEXT_ACTION_CREATE_CAM_SCRIPT = 3,
    CONTEXT_ACTION_CREATE_FOLDER = 4,
    CONTEXT_ACTION_CREATE_SCENE = 5,
    CONTEXT_ACTION_DELETE = 6,
    CONTEXT_ACTION_RENAME = 7
} EditorContextActionId;

typedef struct ContextMenuItem {
    uint32_t action_id;
    char label[CONTEXT_MENU_NAME_MAX_LEN];
    bool is_enabled;
} ContextMenuItem;

#endif
