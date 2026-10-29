#include "editor/editor_panel_hierarchy.h"
#include <string.h>

static void hierarchy_copy_str(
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

EngineResult editor_panel_hierarchy_init(
    EditorPanelHierarchy *panel,
    Allocator *allocator)
{
    if (panel == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelHierarchy));
    panel->allocator = allocator;
    panel->node_count = EDITOR_U32_ZERO;
    panel->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_cleanup(
    EditorPanelHierarchy *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelHierarchy));
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_add_node(
    EditorPanelHierarchy *panel,
    Handle entity,
    const char *name,
    Handle parent,
    bool has_parent)
{
    if (panel == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (panel->node_count >= EDITOR_HIERARCHY_MAX_NODES) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            return ENGINE_RESULT_ERR_ALREADY_EXISTS;
        }
    }
    EditorHierarchyNode *node = &panel->nodes[panel->node_count];
    node->entity = entity;
    hierarchy_copy_str(node->name, sizeof(node->name), name);
    node->parent = parent;
    node->has_parent = has_parent;
    node->child_count = EDITOR_U32_ZERO;
    node->is_expanded = true;
    node->is_selected = false;
    node->is_visible = true;

    if (has_parent) {
        for (uint32_t p = EDITOR_U32_ZERO; p < panel->node_count; p += EDITOR_U32_ONE) {
            if (resource_handle_equals(panel->nodes[p].entity, parent)) {
                panel->nodes[p].child_count += EDITOR_U32_ONE;
                break;
            }
        }
    }

    panel->node_count += EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_remove_node(
    EditorPanelHierarchy *panel,
    Handle entity)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t found_idx = EDITOR_HIERARCHY_MAX_NODES;
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            found_idx = i;
            break;
        }
    }
    if (found_idx >= panel->node_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }

    if (panel->nodes[found_idx].has_parent) {
        Handle parent = panel->nodes[found_idx].parent;
        for (uint32_t p = EDITOR_U32_ZERO; p < panel->node_count; p += EDITOR_U32_ONE) {
            if (resource_handle_equals(panel->nodes[p].entity, parent) && panel->nodes[p].child_count > EDITOR_U32_ZERO) {
                panel->nodes[p].child_count -= EDITOR_U32_ONE;
                break;
            }
        }
    }

    if (panel->has_selection && resource_handle_equals(panel->selected_entity, entity)) {
        panel->has_selection = false;
    }

    for (uint32_t i = found_idx; i + EDITOR_U32_ONE < panel->node_count; i += EDITOR_U32_ONE) {
        panel->nodes[i] = panel->nodes[i + EDITOR_U32_ONE];
    }
    panel->node_count -= EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_select(
    EditorPanelHierarchy *panel,
    Handle entity)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    bool found = false;
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            panel->nodes[i].is_selected = true;
            found = true;
        } else {
            panel->nodes[i].is_selected = false;
        }
    }
    if (!found) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    panel->selected_entity = entity;
    panel->has_selection = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_clear_selection(
    EditorPanelHierarchy *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        panel->nodes[i].is_selected = false;
    }
    panel->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_set_expanded(
    EditorPanelHierarchy *panel,
    Handle entity,
    bool is_expanded)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            panel->nodes[i].is_expanded = is_expanded;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_panel_hierarchy_set_visibility(
    EditorPanelHierarchy *panel,
    Handle entity,
    bool is_visible)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            panel->nodes[i].is_visible = is_visible;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_panel_hierarchy_set_filter(
    EditorPanelHierarchy *panel,
    const char *filter)
{
    if (panel == NULL || filter == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    hierarchy_copy_str(panel->filter, sizeof(panel->filter), filter);
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_hierarchy_get_node(
    const EditorPanelHierarchy *panel,
    Handle entity,
    const EditorHierarchyNode **out_node)
{
    if (panel == NULL || out_node == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->node_count; i += EDITOR_U32_ONE) {
        if (resource_handle_equals(panel->nodes[i].entity, entity)) {
            *out_node = &panel->nodes[i];
            return ENGINE_RESULT_OK;
        }
    }
    *out_node = NULL;
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
