#ifndef EDITOR_EDITOR_MENU_BAR_H
#define EDITOR_EDITOR_MENU_BAR_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_menu_bar_defs.h"

typedef struct EditorMenuItem {
    uint32_t action_id;
    char label[EDITOR_MENU_ITEM_NAME_MAX_LEN];
    char shortcut[EDITOR_MENU_SHORTCUT_MAX_LEN];
    bool is_enabled;
} EditorMenuItem;

typedef struct EditorMenuDropdown {
    char title[EDITOR_MENU_ITEM_NAME_MAX_LEN];
    EditorMenuItem items[EDITOR_MENU_MAX_ITEMS];
    size_t item_count;
    bool is_open;
} EditorMenuDropdown;

typedef struct EditorMenuBar {
    EditorMenuDropdown menus[EDITOR_MENU_MAX_MENUS];
    size_t menu_count;
    int32_t active_menu_index;
} EditorMenuBar;

ENGINE_NODISCARD EngineResult editor_menu_bar_init(
    EditorMenuBar *menu_bar);

ENGINE_NODISCARD size_t editor_menu_bar_get_menu_count(
    const EditorMenuBar *menu_bar);

ENGINE_NODISCARD const EditorMenuDropdown *editor_menu_bar_get_menu(
    const EditorMenuBar *menu_bar,
    size_t menu_index);

ENGINE_NODISCARD EngineResult editor_menu_bar_toggle_menu(
    EditorMenuBar *menu_bar,
    size_t menu_index);

ENGINE_NODISCARD EngineResult editor_menu_bar_close_all(
    EditorMenuBar *menu_bar);

ENGINE_NODISCARD EngineResult editor_menu_bar_trigger_action(
    EditorMenuBar *menu_bar,
    uint32_t action_id,
    uint32_t *out_triggered_action);

#endif
