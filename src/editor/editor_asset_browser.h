#ifndef EDITOR_EDITOR_ASSET_BROWSER_H
#define EDITOR_EDITOR_ASSET_BROWSER_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "editor/editor_asset_browser_defs.h"

typedef struct EditorAssetBrowser {
    char current_path[ASSET_BROWSER_PATH_MAX_LEN];
    AssetBrowserItem items[ASSET_BROWSER_MAX_ITEMS];
    size_t item_count;
    int32_t selected_index;
} EditorAssetBrowser;

ENGINE_NODISCARD EngineResult editor_asset_browser_init(
    EditorAssetBrowser *browser);

ENGINE_NODISCARD EngineResult editor_asset_browser_navigate(
    EditorAssetBrowser *browser,
    const char *dir_name);

ENGINE_NODISCARD EngineResult editor_asset_browser_navigate_up(
    EditorAssetBrowser *browser);

ENGINE_NODISCARD EngineResult editor_asset_browser_add_file(
    EditorAssetBrowser *browser,
    const char *name,
    AssetBrowserItemType type,
    size_t size);

ENGINE_NODISCARD size_t editor_asset_browser_get_count(
    const EditorAssetBrowser *browser);

ENGINE_NODISCARD const AssetBrowserItem *editor_asset_browser_get_item(
    const EditorAssetBrowser *browser,
    size_t index);

ENGINE_NODISCARD const char *editor_asset_browser_get_path(
    const EditorAssetBrowser *browser);

#endif
