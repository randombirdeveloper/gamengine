#include "editor/editor_panel_assets.h"
#include <string.h>

static void assets_copy_string(
    char *dest,
    size_t dest_size,
    const char *src)
{
    size_t idx = (size_t)EDITOR_U32_ZERO;
    if (dest == NULL || dest_size == (size_t)EDITOR_U32_ZERO) {
        return;
    }
    if (src == NULL) {
        dest[(size_t)EDITOR_U32_ZERO] = (char)EDITOR_U32_ZERO;
        return;
    }
    while (idx + (size_t)EDITOR_U32_ONE < dest_size && src[idx] != (char)EDITOR_U32_ZERO) {
        dest[idx] = src[idx];
        idx += (size_t)EDITOR_U32_ONE;
    }
    dest[idx] = (char)EDITOR_U32_ZERO;
}

EngineResult editor_panel_assets_init(
    EditorPanelAssets *panel,
    Allocator *allocator)
{
    if (panel == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelAssets));
    panel->allocator = allocator;
    panel->item_count = EDITOR_U32_ZERO;
    panel->has_selection = false;
    assets_copy_string(panel->current_directory, EDITOR_ASSET_PATH_MAX_LEN, EDITOR_ASSETS_DEFAULT_DIR);
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_cleanup(
    EditorPanelAssets *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(panel, (int)EDITOR_U32_ZERO, sizeof(EditorPanelAssets));
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_add_item(
    EditorPanelAssets *panel,
    const char *name,
    const char *path,
    EditorAssetType type,
    size_t file_size)
{
    if (panel == NULL || name == NULL || path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (panel->item_count >= EDITOR_ASSETS_MAX_ITEMS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = panel->item_count;
    assets_copy_string(panel->items[idx].name, EDITOR_PANEL_NAME_MAX_LEN, name);
    assets_copy_string(panel->items[idx].path, EDITOR_ASSET_PATH_MAX_LEN, path);
    panel->items[idx].type = type;
    panel->items[idx].file_size = file_size;
    panel->item_count += EDITOR_U32_ONE;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_clear_items(
    EditorPanelAssets *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->item_count = EDITOR_U32_ZERO;
    panel->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_set_directory(
    EditorPanelAssets *panel,
    const char *directory_path)
{
    if (panel == NULL || directory_path == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    assets_copy_string(panel->current_directory, EDITOR_ASSET_PATH_MAX_LEN, directory_path);
    panel->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_select(
    EditorPanelAssets *panel,
    uint32_t item_idx)
{
    if (panel == NULL || item_idx >= panel->item_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->selected_idx = item_idx;
    panel->has_selection = true;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_clear_selection(
    EditorPanelAssets *panel)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    panel->has_selection = false;
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_set_filter(
    EditorPanelAssets *panel,
    const char *filter)
{
    if (panel == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    assets_copy_string(panel->filter_buffer, EDITOR_FILTER_MAX_LEN, filter);
    return ENGINE_RESULT_OK;
}

EngineResult editor_panel_assets_get_item(
    const EditorPanelAssets *panel,
    uint32_t item_idx,
    const EditorAssetItem **out_item)
{
    if (panel == NULL || item_idx >= panel->item_count || out_item == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_item = &panel->items[item_idx];
    return ENGINE_RESULT_OK;
}
