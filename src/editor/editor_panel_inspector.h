#ifndef EDITOR_EDITOR_PANEL_INSPECTOR_H
#define EDITOR_EDITOR_PANEL_INSPECTOR_H

#include "editor/editor_defs.h"

typedef struct EditorInspectorField {
    char name[EDITOR_FIELD_NAME_MAX_LEN];
    EditorFieldType type;
    uint32_t byte_offset;
    float min_val;
    float max_val;
} EditorInspectorField;

typedef struct EditorInspectorComponent {
    char name[EDITOR_COMPONENT_NAME_MAX_LEN];
    uint32_t component_id;
    EditorInspectorField fields[EDITOR_MAX_FIELDS_PER_COMP];
    uint32_t field_count;
    bool is_expanded;
} EditorInspectorComponent;

typedef struct EditorPanelInspector {
    Allocator *allocator;
    Handle target_entity;
    bool has_target;
    EditorInspectorComponent components[EDITOR_MAX_INSPECTED_COMPS];
    uint32_t component_count;
} EditorPanelInspector;

ENGINE_NODISCARD EngineResult editor_panel_inspector_init(
    EditorPanelInspector *panel,
    Allocator *allocator);

EngineResult editor_panel_inspector_cleanup(
    EditorPanelInspector *panel);

ENGINE_NODISCARD EngineResult editor_panel_inspector_set_target(
    EditorPanelInspector *panel,
    Handle entity);

EngineResult editor_panel_inspector_clear_target(
    EditorPanelInspector *panel);

ENGINE_NODISCARD EngineResult editor_panel_inspector_register_component(
    EditorPanelInspector *panel,
    uint32_t component_id,
    const char *name);

ENGINE_NODISCARD EngineResult editor_panel_inspector_add_field(
    EditorPanelInspector *panel,
    uint32_t component_id,
    const char *field_name,
    EditorFieldType field_type,
    uint32_t byte_offset,
    float min_val,
    float max_val);

ENGINE_NODISCARD EngineResult editor_panel_inspector_toggle_expanded(
    EditorPanelInspector *panel,
    uint32_t component_id);

ENGINE_NODISCARD EngineResult editor_panel_inspector_get_component(
    const EditorPanelInspector *panel,
    uint32_t component_id,
    const EditorInspectorComponent **out_comp);

#endif
