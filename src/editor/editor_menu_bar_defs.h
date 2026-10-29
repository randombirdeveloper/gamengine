#ifndef EDITOR_EDITOR_MENU_BAR_DEFS_H
#define EDITOR_EDITOR_MENU_BAR_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define EDITOR_MENU_MAX_MENUS ((size_t)4U)
#define EDITOR_MENU_MAX_ITEMS ((size_t)8U)
#define EDITOR_MENU_ITEM_NAME_MAX_LEN ((size_t)24U)
#define EDITOR_MENU_SHORTCUT_MAX_LEN ((size_t)16U)

#define EDITOR_MENU_ZERO_SZ ((size_t)0U)
#define EDITOR_MENU_ONE_SZ ((size_t)1U)
#define EDITOR_MENU_NO_ACTIVE ((int32_t)-1)

#define MENU_IDX_FILE ((size_t)0U)
#define MENU_IDX_EDIT ((size_t)1U)
#define MENU_IDX_ENTITY ((size_t)2U)
#define MENU_IDX_VIEW ((size_t)3U)

#define MENU_TITLE_FILE "File"
#define MENU_TITLE_EDIT "Edit"
#define MENU_TITLE_ENTITY "Entity"
#define MENU_TITLE_VIEW "View"

#define MENU_ITEM_NEW_PROJ "New Project"
#define MENU_ITEM_OPEN_PROJ "Open Project"
#define MENU_ITEM_SAVE_PROJ "Save Project"
#define MENU_ITEM_CLOSE_PROJ "Close Project"
#define MENU_ITEM_EXIT "Exit"

#define MENU_ITEM_UNDO "Undo"
#define MENU_ITEM_REDO "Redo"
#define MENU_ITEM_DELETE "Delete"

#define MENU_ITEM_ADD_PLAYER "Add Player"
#define MENU_ITEM_ADD_CAMERA "Add Camera"
#define MENU_ITEM_ADD_LIGHT "Add Light"
#define MENU_ITEM_ADD_FLOOR "Add Floor"
#define MENU_ITEM_ADD_SPAWNER "Add Spawner"
#define MENU_ITEM_ADD_PICKUP "Add Pickup"

#define MENU_ITEM_VIEW_GRID "Toggle Grid"
#define MENU_ITEM_VIEW_HIER "Hierarchy"
#define MENU_ITEM_VIEW_INSP "Inspector"
#define MENU_ITEM_VIEW_ASSETS "Assets"
#define MENU_ITEM_VIEW_CONSOLE "Console"

#define MENU_KEY_CTRL_N "Ctrl+N"
#define MENU_KEY_CTRL_O "Ctrl+O"
#define MENU_KEY_CTRL_S "Ctrl+S"
#define MENU_KEY_CTRL_W "Ctrl+W"
#define MENU_KEY_ALT_F4 "Alt+F4"
#define MENU_KEY_CTRL_Z "Ctrl+Z"
#define MENU_KEY_CTRL_Y "Ctrl+Y"
#define MENU_KEY_DEL "Del"
#define MENU_KEY_G "G"
#define MENU_KEY_EMPTY ""

typedef enum EditorMenuActionId {
    MENU_ACTION_NONE = 0,
    MENU_ACTION_FILE_NEW = 1,
    MENU_ACTION_FILE_OPEN = 2,
    MENU_ACTION_FILE_SAVE = 3,
    MENU_ACTION_FILE_CLOSE = 4,
    MENU_ACTION_FILE_EXIT = 5,
    MENU_ACTION_EDIT_UNDO = 6,
    MENU_ACTION_EDIT_REDO = 7,
    MENU_ACTION_EDIT_DELETE = 8,
    MENU_ACTION_ENTITY_PLAYER = 9,
    MENU_ACTION_ENTITY_CAMERA = 10,
    MENU_ACTION_ENTITY_LIGHT = 11,
    MENU_ACTION_ENTITY_FLOOR = 12,
    MENU_ACTION_ENTITY_SPAWNER = 13,
    MENU_ACTION_ENTITY_PICKUP = 14,
    MENU_ACTION_VIEW_GRID = 15,
    MENU_ACTION_VIEW_HIER = 16,
    MENU_ACTION_VIEW_INSP = 17,
    MENU_ACTION_VIEW_ASSETS = 18,
    MENU_ACTION_VIEW_CONSOLE = 19
} EditorMenuActionId;

#endif
