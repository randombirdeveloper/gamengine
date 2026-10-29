#include "editor/editor_component_modal.h"
#include <string.h>

static void add_entry(
    EditorComponentModal *modal,
    EditorComponentTypeId id,
    const char *name,
    const char *cat)
{
    if (modal->entry_count >= MODAL_MAX_COMPONENTS) {
        return;
    }
    ComponentCatalogEntry *e = &modal->entries[modal->entry_count];
    e->type_id = id;
    size_t name_len = strlen(name);
    size_t cat_len = strlen(cat);
    if (name_len < MODAL_NAME_MAX_LEN) {
        memcpy(e->name, name, name_len);
    }
    if (cat_len < MODAL_CATEGORY_MAX_LEN) {
        memcpy(e->category, cat, cat_len);
    }
    modal->entry_count += MODAL_ONE_SZ;
}

static void update_filter(EditorComponentModal *modal)
{
    modal->filtered_count = MODAL_ZERO_SZ;
    size_t f_len = strlen(modal->search_filter);
    for (size_t i = MODAL_ZERO_SZ; i < modal->entry_count; i += MODAL_ONE_SZ) {
        if (f_len == MODAL_ZERO_SZ || strstr(modal->entries[i].name, modal->search_filter) != NULL) {
            modal->filtered_indices[modal->filtered_count] = i;
            modal->filtered_count += MODAL_ONE_SZ;
        }
    }
    if (modal->selected_index >= modal->filtered_count && modal->filtered_count > MODAL_ZERO_SZ) {
        modal->selected_index = modal->filtered_count - MODAL_ONE_SZ;
    }
}

EngineResult editor_component_modal_init(
    EditorComponentModal *modal)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(modal, (int)MODAL_ZERO_SZ, sizeof(EditorComponentModal));
    add_entry(modal, COMP_ID_TRANSFORM3D, MODAL_NAME_TRANSFORM, MODAL_CAT_CORE);
    add_entry(modal, COMP_ID_COLLIDER2D, MODAL_NAME_COLLIDER2D, MODAL_CAT_PHYSICS);
    add_entry(modal, COMP_ID_COLLIDER3D, MODAL_NAME_COLLIDER3D, MODAL_CAT_PHYSICS);
    add_entry(modal, COMP_ID_RIGIDBODY, MODAL_NAME_RIGIDBODY, MODAL_CAT_PHYSICS);
    add_entry(modal, COMP_ID_SPRITE_RENDERER, MODAL_NAME_SPRITE, MODAL_CAT_RENDERING);
    add_entry(modal, COMP_ID_LIGHT2D, MODAL_NAME_LIGHT2D, MODAL_CAT_RENDERING);
    add_entry(modal, COMP_ID_LIGHT3D, MODAL_NAME_LIGHT3D, MODAL_CAT_RENDERING);
    add_entry(modal, COMP_ID_AUDIO_SOURCE, MODAL_NAME_AUDIO, MODAL_CAT_AUDIO);
    add_entry(modal, COMP_ID_SCRIPT, MODAL_NAME_SCRIPT, MODAL_CAT_LOGIC);
    add_entry(modal, COMP_ID_CAMERA, MODAL_NAME_CAMERA, MODAL_CAT_RENDERING);
    update_filter(modal);
    return ENGINE_RESULT_OK;
}

EngineResult editor_component_modal_open(
    EditorComponentModal *modal,
    float spawn_x,
    float spawn_y)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    modal->spawn_x = spawn_x;
    modal->spawn_y = spawn_y;
    modal->is_open = true;
    modal->selected_index = MODAL_ZERO_SZ;
    memset(modal->search_filter, (int)MODAL_ZERO_SZ, MODAL_FILTER_MAX_LEN);
    update_filter(modal);
    return ENGINE_RESULT_OK;
}

EngineResult editor_component_modal_close(
    EditorComponentModal *modal)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    modal->is_open = false;
    return ENGINE_RESULT_OK;
}

bool editor_component_modal_is_open(
    const EditorComponentModal *modal)
{
    return (modal != NULL) && modal->is_open;
}

EngineResult editor_component_modal_set_filter(
    EditorComponentModal *modal,
    const char *filter)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(modal->search_filter, (int)MODAL_ZERO_SZ, MODAL_FILTER_MAX_LEN);
    if (filter != NULL) {
        size_t len = strlen(filter);
        if (len >= MODAL_FILTER_MAX_LEN) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        memcpy(modal->search_filter, filter, len);
    }
    modal->selected_index = MODAL_ZERO_SZ;
    update_filter(modal);
    return ENGINE_RESULT_OK;
}

size_t editor_component_modal_get_filtered_count(
    const EditorComponentModal *modal)
{
    return (modal != NULL) ? modal->filtered_count : MODAL_ZERO_SZ;
}

EngineResult editor_component_modal_select_next(
    EditorComponentModal *modal)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (modal->filtered_count > MODAL_ZERO_SZ && modal->selected_index + MODAL_ONE_SZ < modal->filtered_count) {
        modal->selected_index += MODAL_ONE_SZ;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_component_modal_select_prev(
    EditorComponentModal *modal)
{
    if (modal == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (modal->selected_index > MODAL_ZERO_SZ) {
        modal->selected_index -= MODAL_ONE_SZ;
    }
    return ENGINE_RESULT_OK;
}

EngineResult editor_component_modal_get_selected(
    const EditorComponentModal *modal,
    const ComponentCatalogEntry **out_entry)
{
    if (modal == NULL || out_entry == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (modal->filtered_count == MODAL_ZERO_SZ || modal->selected_index >= modal->filtered_count) {
        *out_entry = NULL;
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    size_t actual_idx = modal->filtered_indices[modal->selected_index];
    *out_entry = &modal->entries[actual_idx];
    return ENGINE_RESULT_OK;
}

EngineResult editor_component_modal_confirm(
    EditorComponentModal *modal,
    EditorComponentTypeId *out_type_id)
{
    if (modal == NULL || out_type_id == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (modal->filtered_count == MODAL_ZERO_SZ || modal->selected_index >= modal->filtered_count) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    size_t actual_idx = modal->filtered_indices[modal->selected_index];
    *out_type_id = modal->entries[actual_idx].type_id;
    modal->is_open = false;
    return ENGINE_RESULT_OK;
}
