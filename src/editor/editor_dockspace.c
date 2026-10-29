#include "editor/editor_dockspace.h"
#include <string.h>

static void editor_dockspace_copy_string(
    char *dest,
    size_t dest_size,
    const char *src)
{
    size_t idx = (size_t)EDITOR_U32_ZERO;
    if (dest_size == (size_t)EDITOR_U32_ZERO) {
        return;
    }
    while (idx + (size_t)EDITOR_U32_ONE < dest_size && src[idx] != (char)EDITOR_U32_ZERO) {
        dest[idx] = src[idx];
        idx += (size_t)EDITOR_U32_ONE;
    }
    dest[idx] = (char)EDITOR_U32_ZERO;
}

EngineResult editor_dockspace_init(
    EditorDockspace *dockspace,
    Allocator *allocator)
{
    if (dockspace == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dockspace, (int)EDITOR_U32_ZERO, sizeof(EditorDockspace));
    dockspace->allocator = allocator;
    dockspace->panel_count = EDITOR_U32_ZERO;
    dockspace->left_ratio = EDITOR_DEFAULT_LEFT_RATIO;
    dockspace->right_ratio = EDITOR_DEFAULT_RIGHT_RATIO;
    dockspace->bottom_ratio = EDITOR_DEFAULT_BOTTOM_RATIO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_dockspace_cleanup(
    EditorDockspace *dockspace)
{
    if (dockspace == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(dockspace, (int)EDITOR_U32_ZERO, sizeof(EditorDockspace));
    return ENGINE_RESULT_OK;
}

EngineResult editor_dockspace_register_panel(
    EditorDockspace *dockspace,
    uint32_t panel_id,
    const char *name,
    EditorDockSlot slot)
{
    if (dockspace == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (dockspace->panel_count >= EDITOR_PANEL_MAX_COUNT) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t idx = EDITOR_U32_ZERO; idx < dockspace->panel_count; idx += EDITOR_U32_ONE) {
        if (dockspace->panels[idx].id == panel_id) {
            return ENGINE_RESULT_ERR_ALREADY_EXISTS;
        }
    }
    EditorDockPanel *panel = &dockspace->panels[dockspace->panel_count];
    panel->id = panel_id;
    editor_dockspace_copy_string(panel->name, sizeof(panel->name), name);
    panel->slot = slot;
    panel->is_open = true;
    panel->is_focused = false;
    memset(&panel->bounds, (int)EDITOR_U32_ZERO, sizeof(UiRect));
    dockspace->panel_count += EDITOR_U32_ONE;
    return editor_dockspace_recalculate(dockspace);
}

EngineResult editor_dockspace_set_container_bounds(
    EditorDockspace *dockspace,
    UiRect bounds)
{
    if (dockspace == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dockspace->container_bounds = bounds;
    return editor_dockspace_recalculate(dockspace);
}

EngineResult editor_dockspace_set_split_ratios(
    EditorDockspace *dockspace,
    float left_ratio,
    float right_ratio,
    float bottom_ratio)
{
    if (dockspace == NULL || left_ratio < EDITOR_F32_ZERO || right_ratio < EDITOR_F32_ZERO ||
        bottom_ratio < EDITOR_F32_ZERO || (left_ratio + right_ratio) >= EDITOR_F32_ONE ||
        bottom_ratio >= EDITOR_F32_ONE) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    dockspace->left_ratio = left_ratio;
    dockspace->right_ratio = right_ratio;
    dockspace->bottom_ratio = bottom_ratio;
    return editor_dockspace_recalculate(dockspace);
}

EngineResult editor_dockspace_recalculate(
    EditorDockspace *dockspace)
{
    if (dockspace == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    const UiRect *cb = &dockspace->container_bounds;
    float top_height = cb->height * (EDITOR_F32_ONE - dockspace->bottom_ratio);
    float left_width = cb->width * dockspace->left_ratio;
    float right_width = cb->width * dockspace->right_ratio;
    float center_width = cb->width - (left_width + right_width);
    float bottom_height = cb->height * dockspace->bottom_ratio;

    for (uint32_t idx = EDITOR_U32_ZERO; idx < dockspace->panel_count; idx += EDITOR_U32_ONE) {
        EditorDockPanel *p = &dockspace->panels[idx];
        if (!p->is_open) {
            memset(&p->bounds, (int)EDITOR_U32_ZERO, sizeof(UiRect));
            continue;
        }
        if (p->slot == EDITOR_DOCK_SLOT_LEFT) {
            p->bounds.x = cb->x;
            p->bounds.y = cb->y;
            p->bounds.width = left_width;
            p->bounds.height = top_height;
        } else if (p->slot == EDITOR_DOCK_SLOT_RIGHT) {
            p->bounds.x = cb->x + cb->width - right_width;
            p->bounds.y = cb->y;
            p->bounds.width = right_width;
            p->bounds.height = top_height;
        } else if (p->slot == EDITOR_DOCK_SLOT_CENTER) {
            p->bounds.x = cb->x + left_width;
            p->bounds.y = cb->y;
            p->bounds.width = center_width;
            p->bounds.height = top_height;
        } else if (p->slot == EDITOR_DOCK_SLOT_BOTTOM) {
            p->bounds.x = cb->x;
            p->bounds.y = cb->y + top_height;
            p->bounds.width = cb->width;
            p->bounds.height = bottom_height;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_dockspace_set_panel_open(
    EditorDockspace *dockspace,
    uint32_t panel_id,
    bool is_open)
{
    if (dockspace == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t idx = EDITOR_U32_ZERO; idx < dockspace->panel_count; idx += EDITOR_U32_ONE) {
        if (dockspace->panels[idx].id == panel_id) {
            dockspace->panels[idx].is_open = is_open;
            return editor_dockspace_recalculate(dockspace);
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_dockspace_get_panel(
    const EditorDockspace *dockspace,
    uint32_t panel_id,
    const EditorDockPanel **out_panel)
{
    if (dockspace == NULL || out_panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t idx = EDITOR_U32_ZERO; idx < dockspace->panel_count; idx += EDITOR_U32_ONE) {
        if (dockspace->panels[idx].id == panel_id) {
            *out_panel = &dockspace->panels[idx];
            return ENGINE_RESULT_OK;
        }
    }
    *out_panel = NULL;
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
