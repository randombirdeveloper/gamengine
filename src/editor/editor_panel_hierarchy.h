#ifndef EDITOR_EDITOR_PANEL_HIERARCHY_H
#define EDITOR_EDITOR_PANEL_HIERARCHY_H

#include "editor/editor_defs.h"

typedef struct EditorHierarchyNode {
    Handle entity;
    char name[EDITOR_PANEL_NAME_MAX_LEN];
    Handle parent;
    bool has_parent;
    uint32_t child_count;
    bool is_expanded;
    bool is_selected;
    bool is_visible;
} EditorHierarchyNode;

typedef struct EditorPanelHierarchy {
    Allocator *allocator;
    EditorHierarchyNode nodes[EDITOR_HIERARCHY_MAX_NODES];
    uint32_t node_count;
    Handle selected_entity;
    bool has_selection;
    char filter[EDITOR_FILTER_MAX_LEN];
} EditorPanelHierarchy;

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_init(
    EditorPanelHierarchy *panel,
    Allocator *allocator);

EngineResult editor_panel_hierarchy_cleanup(
    EditorPanelHierarchy *panel);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_add_node(
    EditorPanelHierarchy *panel,
    Handle entity,
    const char *name,
    Handle parent,
    bool has_parent);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_remove_node(
    EditorPanelHierarchy *panel,
    Handle entity);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_select(
    EditorPanelHierarchy *panel,
    Handle entity);

EngineResult editor_panel_hierarchy_clear_selection(
    EditorPanelHierarchy *panel);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_set_expanded(
    EditorPanelHierarchy *panel,
    Handle entity,
    bool is_expanded);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_set_visibility(
    EditorPanelHierarchy *panel,
    Handle entity,
    bool is_visible);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_set_filter(
    EditorPanelHierarchy *panel,
    const char *filter);

ENGINE_NODISCARD EngineResult editor_panel_hierarchy_get_node(
    const EditorPanelHierarchy *panel,
    Handle entity,
    const EditorHierarchyNode **out_node);

#endif
