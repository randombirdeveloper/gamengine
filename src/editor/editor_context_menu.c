#include "editor/editor_context_menu.h"
#include <string.h>

static void add_menu_item(
    EditorContextMenu *menu,
    uint32_t action_id,
    const char *label)
{
    if (menu->item_count >= CONTEXT_MENU_MAX_ITEMS) {
        return;
    }
    ContextMenuItem *item = &menu->items[menu->item_count];
    item->action_id = action_id;
    item->is_enabled = true;
    memset(item->label, (int)CONTEXT_MENU_ZERO_SZ, CONTEXT_MENU_NAME_MAX_LEN);
    size_t len = (label != NULL) ? strlen(label) : CONTEXT_MENU_ZERO_SZ;
    if (len >= CONTEXT_MENU_NAME_MAX_LEN) {
        len = CONTEXT_MENU_NAME_MAX_LEN - CONTEXT_MENU_ONE_SZ;
    }
    if (label != NULL) {
        memcpy(item->label, label, len);
    }
    menu->item_count += CONTEXT_MENU_ONE_SZ;
}

EngineResult editor_context_menu_init(
    EditorContextMenu *menu)
{
    if (menu == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(menu, (int)CONTEXT_MENU_ZERO_SZ, sizeof(EditorContextMenu));
    menu->is_open = false;

    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT, CONTEXT_LABEL_MOV_SCRIPT);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_CREATE_ACT_SCRIPT, CONTEXT_LABEL_ACT_SCRIPT);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_CREATE_CAM_SCRIPT, CONTEXT_LABEL_CAM_SCRIPT);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_CREATE_FOLDER, CONTEXT_LABEL_FOLDER);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_CREATE_SCENE, CONTEXT_LABEL_SCENE);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_DELETE, CONTEXT_LABEL_DELETE);
    add_menu_item(menu, (uint32_t)CONTEXT_ACTION_RENAME, CONTEXT_LABEL_RENAME);

    return ENGINE_RESULT_OK;
}

EngineResult editor_context_menu_open(
    EditorContextMenu *menu,
    float mouse_x,
    float mouse_y)
{
    if (menu == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    menu->spawn_x = mouse_x;
    menu->spawn_y = mouse_y;
    menu->is_open = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_context_menu_close(
    EditorContextMenu *menu)
{
    if (menu == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    menu->is_open = false;
    return ENGINE_RESULT_OK;
}

bool editor_context_menu_is_open(
    const EditorContextMenu *menu)
{
    return (menu != NULL) && menu->is_open;
}

EngineResult editor_context_menu_trigger(
    EditorContextMenu *menu,
    uint32_t action_id,
    uint32_t *out_action,
    const char **out_template_filename)
{
    if (menu == NULL || out_action == NULL || out_template_filename == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    menu->is_open = false;
    *out_action = action_id;

    switch (action_id) {
    case (uint32_t)CONTEXT_ACTION_CREATE_MOV_SCRIPT:
        *out_template_filename = TPL_FILENAME_MOV;
        break;
    case (uint32_t)CONTEXT_ACTION_CREATE_ACT_SCRIPT:
        *out_template_filename = TPL_FILENAME_ACT;
        break;
    case (uint32_t)CONTEXT_ACTION_CREATE_CAM_SCRIPT:
        *out_template_filename = TPL_FILENAME_CAM;
        break;
    case (uint32_t)CONTEXT_ACTION_CREATE_FOLDER:
        *out_template_filename = TPL_FILENAME_FOLDER;
        break;
    case (uint32_t)CONTEXT_ACTION_CREATE_SCENE:
        *out_template_filename = TPL_FILENAME_SCENE;
        break;
    default:
        *out_template_filename = NULL;
        break;
    }

    return ENGINE_RESULT_OK;
}
