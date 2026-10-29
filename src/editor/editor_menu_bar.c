#include "editor/editor_menu_bar.h"
#include <string.h>

static void add_item(
    EditorMenuDropdown *dropdown,
    uint32_t action_id,
    const char *label,
    const char *shortcut)
{
    if (dropdown->item_count >= EDITOR_MENU_MAX_ITEMS) {
        return;
    }
    EditorMenuItem *it = &dropdown->items[dropdown->item_count];
    it->action_id = action_id;
    it->is_enabled = true;
    memset(it->label, (int)EDITOR_MENU_ZERO_SZ, EDITOR_MENU_ITEM_NAME_MAX_LEN);
    memset(it->shortcut, (int)EDITOR_MENU_ZERO_SZ, EDITOR_MENU_SHORTCUT_MAX_LEN);
    memcpy(it->label, label, strlen(label));
    memcpy(it->shortcut, shortcut, strlen(shortcut));
    dropdown->item_count += EDITOR_MENU_ONE_SZ;
}

static void init_file_menu(EditorMenuDropdown *d)
{
    memcpy(d->title, MENU_TITLE_FILE, strlen(MENU_TITLE_FILE));
    add_item(d, (uint32_t)MENU_ACTION_FILE_NEW, MENU_ITEM_NEW_PROJ, MENU_KEY_CTRL_N);
    add_item(d, (uint32_t)MENU_ACTION_FILE_OPEN, MENU_ITEM_OPEN_PROJ, MENU_KEY_CTRL_O);
    add_item(d, (uint32_t)MENU_ACTION_FILE_SAVE, MENU_ITEM_SAVE_PROJ, MENU_KEY_CTRL_S);
    add_item(d, (uint32_t)MENU_ACTION_FILE_CLOSE, MENU_ITEM_CLOSE_PROJ, MENU_KEY_CTRL_W);
    add_item(d, (uint32_t)MENU_ACTION_FILE_EXIT, MENU_ITEM_EXIT, MENU_KEY_ALT_F4);
}

static void init_edit_menu(EditorMenuDropdown *d)
{
    memcpy(d->title, MENU_TITLE_EDIT, strlen(MENU_TITLE_EDIT));
    add_item(d, (uint32_t)MENU_ACTION_EDIT_UNDO, MENU_ITEM_UNDO, MENU_KEY_CTRL_Z);
    add_item(d, (uint32_t)MENU_ACTION_EDIT_REDO, MENU_ITEM_REDO, MENU_KEY_CTRL_Y);
    add_item(d, (uint32_t)MENU_ACTION_EDIT_DELETE, MENU_ITEM_DELETE, MENU_KEY_DEL);
}

static void init_entity_menu(EditorMenuDropdown *d)
{
    memcpy(d->title, MENU_TITLE_ENTITY, strlen(MENU_TITLE_ENTITY));
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_PLAYER, MENU_ITEM_ADD_PLAYER, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_CAMERA, MENU_ITEM_ADD_CAMERA, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_LIGHT, MENU_ITEM_ADD_LIGHT, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_FLOOR, MENU_ITEM_ADD_FLOOR, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_SPAWNER, MENU_ITEM_ADD_SPAWNER, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_ENTITY_PICKUP, MENU_ITEM_ADD_PICKUP, MENU_KEY_EMPTY);
}

static void init_view_menu(EditorMenuDropdown *d)
{
    memcpy(d->title, MENU_TITLE_VIEW, strlen(MENU_TITLE_VIEW));
    add_item(d, (uint32_t)MENU_ACTION_VIEW_GRID, MENU_ITEM_VIEW_GRID, MENU_KEY_G);
    add_item(d, (uint32_t)MENU_ACTION_VIEW_HIER, MENU_ITEM_VIEW_HIER, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_VIEW_INSP, MENU_ITEM_VIEW_INSP, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_VIEW_ASSETS, MENU_ITEM_VIEW_ASSETS, MENU_KEY_EMPTY);
    add_item(d, (uint32_t)MENU_ACTION_VIEW_CONSOLE, MENU_ITEM_VIEW_CONSOLE, MENU_KEY_EMPTY);
}

EngineResult editor_menu_bar_init(
    EditorMenuBar *menu_bar)
{
    if (menu_bar == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(menu_bar, (int)EDITOR_MENU_ZERO_SZ, sizeof(EditorMenuBar));
    menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;

    init_file_menu(&menu_bar->menus[MENU_IDX_FILE]);
    init_edit_menu(&menu_bar->menus[MENU_IDX_EDIT]);
    init_entity_menu(&menu_bar->menus[MENU_IDX_ENTITY]);
    init_view_menu(&menu_bar->menus[MENU_IDX_VIEW]);

    menu_bar->menu_count = EDITOR_MENU_MAX_MENUS;
    return ENGINE_RESULT_OK;
}

size_t editor_menu_bar_get_menu_count(
    const EditorMenuBar *menu_bar)
{
    return (menu_bar != NULL) ? menu_bar->menu_count : EDITOR_MENU_ZERO_SZ;
}

const EditorMenuDropdown *editor_menu_bar_get_menu(
    const EditorMenuBar *menu_bar,
    size_t menu_index)
{
    if (menu_bar == NULL || menu_index >= menu_bar->menu_count) {
        return NULL;
    }
    return &menu_bar->menus[menu_index];
}

EngineResult editor_menu_bar_toggle_menu(
    EditorMenuBar *menu_bar,
    size_t menu_index)
{
    if (menu_bar == NULL || menu_index >= menu_bar->menu_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bool was_open = menu_bar->menus[menu_index].is_open;
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        menu_bar->menus[i].is_open = false;
    }
    if (!was_open) {
        menu_bar->menus[menu_index].is_open = true;
        menu_bar->active_menu_index = (int32_t)menu_index;
    } else {
        menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_menu_bar_close_all(
    EditorMenuBar *menu_bar)
{
    if (menu_bar == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t i = EDITOR_MENU_ZERO_SZ; i < menu_bar->menu_count; ++i) {
        menu_bar->menus[i].is_open = false;
    }
    menu_bar->active_menu_index = EDITOR_MENU_NO_ACTIVE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_menu_bar_trigger_action(
    EditorMenuBar *menu_bar,
    uint32_t action_id,
    uint32_t *out_triggered_action)
{
    if (menu_bar == NULL || out_triggered_action == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = editor_menu_bar_close_all(menu_bar);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    *out_triggered_action = action_id;
    return ENGINE_RESULT_OK;
}
