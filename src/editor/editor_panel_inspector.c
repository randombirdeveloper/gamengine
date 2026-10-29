#include "editor/editor_panel_inspector.h"
#include <string.h>

static void inspector_copy_str(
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

EngineResult editor_panel_inspector_init(
    EditorPanelInspector *panel,
    Allocator *allocator)
{
    if (panel == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelInspector));
    panel->allocator = allocator;
    panel->has_target = false;
    panel->component_count = EDITOR_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_cleanup(
    EditorPanelInspector *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelInspector));
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_set_target(
    EditorPanelInspector *panel,
    Handle entity)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->target_entity = entity;
    panel->has_target = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_clear_target(
    EditorPanelInspector *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->has_target = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_register_component(
    EditorPanelInspector *panel,
    uint32_t component_id,
    const char *name)
{
    if (panel == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (panel->component_count >= EDITOR_MAX_INSPECTED_COMPS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->component_count; i += EDITOR_U32_ONE) {
        if (panel->components[i].component_id == component_id) {
            return ENGINE_RESULT_ERR_ALREADY_EXISTS;
        }
    }
    EditorInspectorComponent *comp = &panel->components[panel->component_count];
    comp->component_id = component_id;
    inspector_copy_str(comp->name, sizeof(comp->name), name);
    comp->field_count = EDITOR_U32_ZERO;
    comp->is_expanded = true;
    panel->component_count += EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_add_field(
    EditorPanelInspector *panel,
    uint32_t component_id,
    const char *field_name,
    EditorFieldType field_type,
    uint32_t byte_offset,
    float min_val,
    float max_val)
{
    if (panel == NULL || field_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EditorInspectorComponent *target_comp = NULL;
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->component_count; i += EDITOR_U32_ONE) {
        if (panel->components[i].component_id == component_id) {
            target_comp = &panel->components[i];
            break;
        }
    }
    if (target_comp == NULL) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (target_comp->field_count >= EDITOR_MAX_FIELDS_PER_COMP) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    EditorInspectorField *field = &target_comp->fields[target_comp->field_count];
    inspector_copy_str(field->name, sizeof(field->name), field_name);
    field->type = field_type;
    field->byte_offset = byte_offset;
    field->min_val = min_val;
    field->max_val = max_val;
    target_comp->field_count += EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_inspector_toggle_expanded(
    EditorPanelInspector *panel,
    uint32_t component_id)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->component_count; i += EDITOR_U32_ONE) {
        if (panel->components[i].component_id == component_id) {
            panel->components[i].is_expanded = !panel->components[i].is_expanded;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_panel_inspector_get_component(
    const EditorPanelInspector *panel,
    uint32_t component_id,
    const EditorInspectorComponent **out_comp)
{
    if (panel == NULL || out_comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = EDITOR_U32_ZERO; i < panel->component_count; i += EDITOR_U32_ONE) {
        if (panel->components[i].component_id == component_id) {
            *out_comp = &panel->components[i];
            return ENGINE_RESULT_OK;
        }
    }
    *out_comp = NULL;
    return ENGINE_RESULT_ERR_NOT_FOUND;
}
