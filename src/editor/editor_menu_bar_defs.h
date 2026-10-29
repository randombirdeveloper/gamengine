#ifndef EDITOR_EDITOR_MENU_BAR_DEFS_H
#define EDITOR_EDITOR_MENU_BAR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define EDITOR_MENU_MAX_MENUS ((size_t)8U)
#define EDITOR_MENU_MAX_ITEMS ((size_t)10U)
#define EDITOR_MENU_ITEM_NAME_MAX_LEN ((size_t)28U)
#define EDITOR_MENU_SHORTCUT_MAX_LEN ((size_t)16U)

#define EDITOR_MENU_ZERO_SZ ((size_t)0U)
#define EDITOR_MENU_ONE_SZ ((size_t)1U)
#define EDITOR_MENU_TWO_SZ ((size_t)2U)
#define EDITOR_MENU_NO_ACTIVE ((int32_t)-1)

#define MENU_INT_ZERO ((int32_t)0)
#define MENU_INT_ONE ((int32_t)1)
#define MENU_INT_TWO ((int32_t)2)
#define MENU_INT_FOUR ((int32_t)4)
#define MENU_INT_EIGHT ((int32_t)8)
#define MENU_F32_ZERO (0.0f)
#define MENU_CHAR_NULL ((char)'\0')

#define MENU_IDX_FILE ((size_t)0U)
#define MENU_IDX_EDIT ((size_t)1U)
#define MENU_IDX_ASSETS ((size_t)2U)
#define MENU_IDX_GAMEOBJ ((size_t)3U)
#define MENU_IDX_COMP ((size_t)4U)
#define MENU_IDX_WINDOW ((size_t)5U)
#define MENU_IDX_BUILD ((size_t)6U)
#define MENU_IDX_HELP ((size_t)7U)
#define MENU_IDX_ENTITY ((size_t)3U)

#define MENU_TITLE_FILE "File"
#define MENU_TITLE_EDIT "Edit"
#define MENU_TITLE_ASSETS "Assets"
#define MENU_TITLE_GAMEOBJ "GameObject"
#define MENU_TITLE_COMP "Component"
#define MENU_TITLE_WINDOW "Window"
#define MENU_TITLE_BUILD "Build"
#define MENU_TITLE_HELP "Help"
#define MENU_TITLE_ENTITY "GameObject"
#define MENU_STR_UNITY "Unity"

#define MENU_ITEM_NEW_PROJ "New Project"
#define MENU_ITEM_OPEN_PROJ "Open Project"
#define MENU_ITEM_SAVE_PROJ "Save Project"
#define MENU_ITEM_BUILD_EXE "Build Game (EXE)"
#define MENU_ITEM_CLOSE_PROJ "Close Project"
#define MENU_ITEM_EXIT "Exit"

#define MENU_ITEM_UNDO "Undo"
#define MENU_ITEM_REDO "Redo"
#define MENU_ITEM_DELETE "Delete"
#define MENU_ITEM_SELECT_ALL "Select All"

#define MENU_ITEM_ASSET_SCRIPT "Create Script"
#define MENU_ITEM_ASSET_MAT "Create Material"
#define MENU_ITEM_ASSET_SCENE "Create Scene"
#define MENU_ITEM_ASSET_REFRESH "Refresh Assets"
#define MENU_ITEM_ASSET_IMPORT "Import Asset..."

#define MENU_ITEM_OBJ_EMPTY "Create Empty"
#define MENU_ITEM_OBJ_CUBE "3D Object -> Cube"
#define MENU_ITEM_OBJ_SPHERE "3D Object -> Sphere"
#define MENU_ITEM_OBJ_SPRITE "2D Object -> Sprite"
#define MENU_ITEM_ADD_PLAYER "Player Character"
#define MENU_ITEM_ADD_LIGHT "Directional Light"

#define MENU_ITEM_COMP_TRANSFORM "Transform"
#define MENU_ITEM_COMP_RIGIDBODY "Physics -> RigidBody"
#define MENU_ITEM_COMP_COLLIDER "Physics -> Collider"
#define MENU_ITEM_COMP_RENDERER "Renderer -> Mesh"
#define MENU_ITEM_COMP_CATALOG "Component Catalog..."

#define MENU_ITEM_WIN_LAYOUT_2X3 "Layout: 2 by 3"
#define MENU_ITEM_WIN_LAYOUT_DEF "Layout: Default"
#define MENU_ITEM_WIN_LAYOUT_TALL "Layout: Tall"
#define MENU_ITEM_WIN_LAYOUT_WIDE "Layout: Wide"
#define MENU_ITEM_VIEW_HIER "Hierarchy Panel"
#define MENU_ITEM_VIEW_INSP "Inspector Panel"
#define MENU_ITEM_VIEW_ASSETS "Assets Panel"
#define MENU_ITEM_VIEW_CONSOLE "Console Panel"

#define MENU_ITEM_BUILD_RUN "Build & Run"
#define MENU_ITEM_BUILD_CLEAN "Clean Build Cache"

#define MENU_ITEM_HELP_CONTROLS "Engine Controls"
#define MENU_ITEM_HELP_SHORTCUTS "Shortcuts Reference"
#define MENU_ITEM_HELP_ABOUT "About Engine"

#define MENU_KEY_CTRL_N "Ctrl+N"
#define MENU_KEY_CTRL_O "Ctrl+O"
#define MENU_KEY_CTRL_S "Ctrl+S"
#define MENU_KEY_CTRL_B "Ctrl+B"
#define MENU_KEY_CTRL_F5 "Ctrl+F5"
#define MENU_KEY_CTRL_W "Ctrl+W"
#define MENU_KEY_ALT_F4 "Alt+F4"
#define MENU_KEY_CTRL_Z "Ctrl+Z"
#define MENU_KEY_CTRL_Y "Ctrl+Y"
#define MENU_KEY_CTRL_A "Ctrl+A"
#define MENU_KEY_DEL "Del"
#define MENU_KEY_F1 "F1"
#define MENU_KEY_EMPTY ""

#define MENU_BAR_HEIGHT_PX ((int32_t)18)
#define MENU_BAR_PAD_X ((int32_t)8)
#define MENU_BAR_ITEM_PAD_X ((int32_t)10)
#define MENU_BAR_START_X ((int32_t)48)
#define MENU_ITEM_HEIGHT_PX ((int32_t)20)
#define MENU_DROPDOWN_WIDTH_PX ((int32_t)180)
#define MENU_DROPDOWN_PAD_Y ((int32_t)4)
#define MENU_FONT_SCALE ((uint32_t)1U)

#define MENU_COLOR_BAR_BG ((uint32_t)0x1E1E1EU)
#define MENU_COLOR_ITEM_HOVER ((uint32_t)0x333333U)
#define MENU_COLOR_DROPDOWN_BG ((uint32_t)0x252526U)
#define MENU_COLOR_DROPDOWN_BORDER ((uint32_t)0x454545U)
#define MENU_COLOR_SELECT_BG ((uint32_t)0x094771U)
#define MENU_COLOR_TEXT_NORMAL ((uint32_t)0xCCCCCCU)
#define MENU_COLOR_TEXT_HOVER ((uint32_t)0xFFFFFFU)
#define MENU_COLOR_TEXT_SHORTCUT ((uint32_t)0x808080U)

#define MENU_DESCS_TOTAL_COUNT ((size_t)32U)

typedef enum EditorMenuActionId {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_FILE_NEW = 1,
    MENU_ACTION_FILE_OPEN = 2,
    MENU_ACTION_FILE_SAVE = 3,
    MENU_ACTION_FILE_BUILD = 4,
    MENU_ACTION_FILE_CLOSE = 5,
    MENU_ACTION_FILE_EXIT = 6,
    MENU_ACTION_EDIT_UNDO = 7,
    MENU_ACTION_EDIT_REDO = 8,
    MENU_ACTION_EDIT_DELETE = 9,
    MENU_ACTION_EDIT_SELECT_ALL = 10,
    MENU_ACTION_ASSET_SCRIPT = 11,
    MENU_ACTION_ASSET_MAT = 12,
    MENU_ACTION_ASSET_SCENE = 13,
    MENU_ACTION_ASSET_REFRESH = 14,
    MENU_ACTION_ASSET_IMPORT = 15,
    MENU_ACTION_GAMEOBJ_EMPTY = 16,
    MENU_ACTION_GAMEOBJ_CUBE = 17,
    MENU_ACTION_GAMEOBJ_SPHERE = 18,
    MENU_ACTION_GAMEOBJ_SPRITE = 19,
    MENU_ACTION_ENTITY_PLAYER = 20,
    MENU_ACTION_ENTITY_LIGHT = 21,
    MENU_ACTION_COMP_TRANSFORM = 22,
    MENU_ACTION_COMP_RIGIDBODY = 23,
    MENU_ACTION_COMP_COLLIDER = 24,
    MENU_ACTION_COMP_RENDERER = 25,
    MENU_ACTION_COMP_CATALOG = 26,
    MENU_ACTION_WIN_LAYOUT_2X3 = 27,
    MENU_ACTION_WIN_LAYOUT_DEF = 28,
    MENU_ACTION_WIN_LAYOUT_TALL = 29,
    MENU_ACTION_WIN_LAYOUT_WIDE = 30,
    MENU_ACTION_VIEW_HIER = 31,
    MENU_ACTION_VIEW_INSP = 32,
    MENU_ACTION_VIEW_ASSETS = 33,
    MENU_ACTION_VIEW_CONSOLE = 34,
    MENU_ACTION_BUILD_EXE = 35,
    MENU_ACTION_BUILD_RUN = 36,
    MENU_ACTION_BUILD_CLEAN = 37,
    MENU_ACTION_HELP_CONTROLS = 38,
    MENU_ACTION_HELP_SHORTCUTS = 39,
    MENU_ACTION_HELP_ABOUT = 40
} EditorMenuActionId;

typedef struct EditorMenuItemDesc {
    size_t menu_idx;
    uint32_t action_id;
    const char *label;
    const char *shortcut;
} EditorMenuItemDesc;

#endif
