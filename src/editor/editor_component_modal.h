#ifndef EDITOR_EDITOR_COMPONENT_MODAL_H
#define EDITOR_EDITOR_COMPONENT_MODAL_H

#include <stdbool.h>
#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_component_modal_defs.h"

typedef struct EditorComponentModal {
    ComponentCatalogEntry entries[MODAL_MAX_COMPONENTS];
    size_t entry_count;
    size_t filtered_indices[MODAL_MAX_COMPONENTS];
    size_t filtered_count;
    size_t selected_index;
    char search_filter[MODAL_FILTER_MAX_LEN];
    float spawn_x;
    float spawn_y;
    bool is_open;
} EditorComponentModal;

ENGINE_NODISCARD EngineResult editor_component_modal_init(
    EditorComponentModal *modal);

ENGINE_NODISCARD EngineResult editor_component_modal_open(
    EditorComponentModal *modal,
    float spawn_x,
    float spawn_y);

ENGINE_NODISCARD EngineResult editor_component_modal_close(
    EditorComponentModal *modal);

ENGINE_NODISCARD bool editor_component_modal_is_open(
    const EditorComponentModal *modal);

ENGINE_NODISCARD EngineResult editor_component_modal_set_filter(
    EditorComponentModal *modal,
    const char *filter);

ENGINE_NODISCARD size_t editor_component_modal_get_filtered_count(
    const EditorComponentModal *modal);

ENGINE_NODISCARD EngineResult editor_component_modal_select_next(
    EditorComponentModal *modal);

ENGINE_NODISCARD EngineResult editor_component_modal_select_prev(
    EditorComponentModal *modal);

ENGINE_NODISCARD EngineResult editor_component_modal_get_selected(
    const EditorComponentModal *modal,
    const ComponentCatalogEntry **out_entry);

ENGINE_NODISCARD EngineResult editor_component_modal_confirm(
    EditorComponentModal *modal,
    EditorComponentTypeId *out_type_id);

#endif
