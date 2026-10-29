#ifndef EDITOR_PANEL_ASSETS_H
#define EDITOR_PANEL_ASSETS_H

#include "editor/editor_defs.h"

typedef struct EditorAssetItem
{
    char name[EDITOR_PANEL_NAME_MAX_LEN];
    char path[EDITOR_ASSET_PATH_MAX_LEN];
    EditorAssetType type;
    size_t file_size;
} EditorAssetItem;

typedef struct EditorPanelAssets
{
    Allocator *allocator;
    char current_directory[EDITOR_ASSET_PATH_MAX_LEN];
    uint32_t item_count;
    EditorAssetItem items[EDITOR_ASSETS_MAX_ITEMS];
    uint32_t selected_idx;
    bool has_selection;
    char filter_buffer[EDITOR_FILTER_MAX_LEN];
} EditorPanelAssets;

EngineResult editor_panel_assets_init(
    EditorPanelAssets *panel,
    Allocator *allocator);

EngineResult editor_panel_assets_cleanup(
    EditorPanelAssets *panel);

EngineResult editor_panel_assets_add_item(
    EditorPanelAssets *panel,
    const char *name,
    const char *path,
    EditorAssetType type,
    size_t file_size);

EngineResult editor_panel_assets_clear_items(
    EditorPanelAssets *panel);

EngineResult editor_panel_assets_set_directory(
    EditorPanelAssets *panel,
    const char *directory_path);

EngineResult editor_panel_assets_select(
    EditorPanelAssets *panel,
    uint32_t item_idx);

EngineResult editor_panel_assets_clear_selection(
    EditorPanelAssets *panel);

EngineResult editor_panel_assets_set_filter(
    EditorPanelAssets *panel,
    const char *filter);

EngineResult editor_panel_assets_get_item(
    const EditorPanelAssets *panel,
    uint32_t item_idx,
    const EditorAssetItem **out_item);

#endif
