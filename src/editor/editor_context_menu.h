#ifndef EDITOR_EDITOR_CONTEXT_MENU_H
#define EDITOR_EDITOR_CONTEXT_MENU_H

#include <stdbool.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_context_menu_defs.h"

typedef struct EditorContextMenu {
    ContextMenuItem items[CONTEXT_MENU_MAX_ITEMS];
    size_t item_count;
    float spawn_x;
    float spawn_y;
    bool is_open;
} EditorContextMenu;

ENGINE_NODISCARD EngineResult editor_context_menu_init(
    EditorContextMenu *menu);

ENGINE_NODISCARD EngineResult editor_context_menu_open(
    EditorContextMenu *menu,
    float mouse_x,
    float mouse_y);

ENGINE_NODISCARD EngineResult editor_context_menu_close(
    EditorContextMenu *menu);

ENGINE_NODISCARD bool editor_context_menu_is_open(
    const EditorContextMenu *menu);

ENGINE_NODISCARD EngineResult editor_context_menu_trigger(
    EditorContextMenu *menu,
    uint32_t action_id,
    uint32_t *out_action,
    const char **out_template_filename);

#endif
