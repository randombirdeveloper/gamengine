#include "editor/editor_asset_browser.h"
#include <string.h>

static EngineResult populate_root(EditorAssetBrowser *browser)
{
    browser->item_count = ASSET_BROWSER_ZERO_SZ;
    EngineResult res = editor_asset_browser_add_file(
        browser, DIR_NAME_SCRIPTS, ASSET_ITEM_DIR, ASSET_BROWSER_ZERO_SZ);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_asset_browser_add_file(
        browser, DIR_NAME_SCENES, ASSET_ITEM_DIR, ASSET_BROWSER_ZERO_SZ);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return editor_asset_browser_add_file(
        browser, DIR_NAME_TEXTURES, ASSET_ITEM_DIR, ASSET_BROWSER_ZERO_SZ);
}

static EngineResult populate_scripts(EditorAssetBrowser *browser)
{
    browser->item_count = ASSET_BROWSER_ZERO_SZ;
    EngineResult res = editor_asset_browser_add_file(
        browser, DIR_NAME_MOVEMENTS, ASSET_ITEM_DIR, ASSET_BROWSER_ZERO_SZ);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    res = editor_asset_browser_add_file(
        browser, FILE_NAME_ACTION_TRIG, ASSET_ITEM_SCRIPT, ASSET_BROWSER_DEF_FILE_SIZE);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    return editor_asset_browser_add_file(
        browser, FILE_NAME_CAM_FOLLOW, ASSET_ITEM_SCRIPT, ASSET_BROWSER_DEF_FILE_SIZE);
}

static EngineResult populate_movements(EditorAssetBrowser *browser)
{
    browser->item_count = ASSET_BROWSER_ZERO_SZ;
    return editor_asset_browser_add_file(
        browser, FILE_NAME_PLAYER_MOV, ASSET_ITEM_SCRIPT, ASSET_BROWSER_DEF_FILE_SIZE);
}

static EngineResult populate_scenes(EditorAssetBrowser *browser)
{
    browser->item_count = ASSET_BROWSER_ZERO_SZ;
    return editor_asset_browser_add_file(
        browser, FILE_NAME_MAIN_SCN, ASSET_ITEM_SCENE, ASSET_BROWSER_DEF_FILE_SIZE);
}

static EngineResult populate_textures(EditorAssetBrowser *browser)
{
    browser->item_count = ASSET_BROWSER_ZERO_SZ;
    return editor_asset_browser_add_file(
        browser, FILE_NAME_HERO_TEX, ASSET_ITEM_TEXTURE, ASSET_BROWSER_DEF_FILE_SIZE);
}

EngineResult editor_asset_browser_init(
    EditorAssetBrowser *browser)
{
    if (browser == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(browser, (int)ASSET_BROWSER_ZERO_SZ, sizeof(EditorAssetBrowser));
    memcpy(browser->current_path, DIR_ROOT_PATH, strlen(DIR_ROOT_PATH));
    browser->selected_index = ASSET_BROWSER_NO_SELECTION;
    return populate_root(browser);
}

EngineResult editor_asset_browser_navigate(
    EditorAssetBrowser *browser,
    const char *dir_name)
{
    if (browser == NULL || dir_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (strcmp(dir_name, DIR_NAME_SCRIPTS) == (int)ASSET_BROWSER_ZERO_SZ) {
        memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
        memcpy(browser->current_path, DIR_SCRIPTS_PATH, strlen(DIR_SCRIPTS_PATH));
        return populate_scripts(browser);
    }
    if (strcmp(dir_name, DIR_NAME_MOVEMENTS) == (int)ASSET_BROWSER_ZERO_SZ) {
        memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
        memcpy(browser->current_path, DIR_MOVEMENTS_PATH, strlen(DIR_MOVEMENTS_PATH));
        return populate_movements(browser);
    }
    if (strcmp(dir_name, DIR_NAME_SCENES) == (int)ASSET_BROWSER_ZERO_SZ) {
        memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
        memcpy(browser->current_path, DIR_SCENES_PATH, strlen(DIR_SCENES_PATH));
        return populate_scenes(browser);
    }
    if (strcmp(dir_name, DIR_NAME_TEXTURES) == (int)ASSET_BROWSER_ZERO_SZ) {
        memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
        memcpy(browser->current_path, DIR_TEXTURES_PATH, strlen(DIR_TEXTURES_PATH));
        return populate_textures(browser);
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

EngineResult editor_asset_browser_navigate_up(
    EditorAssetBrowser *browser)
{
    if (browser == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (strcmp(browser->current_path, DIR_MOVEMENTS_PATH) == (int)ASSET_BROWSER_ZERO_SZ) {
        memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
        memcpy(browser->current_path, DIR_SCRIPTS_PATH, strlen(DIR_SCRIPTS_PATH));
        return populate_scripts(browser);
    }
    memset(browser->current_path, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_PATH_MAX_LEN);
    memcpy(browser->current_path, DIR_ROOT_PATH, strlen(DIR_ROOT_PATH));
    return populate_root(browser);
}

EngineResult editor_asset_browser_add_file(
    EditorAssetBrowser *browser,
    const char *name,
    AssetBrowserItemType type,
    size_t size)
{
    if (browser == NULL || name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (browser->item_count >= ASSET_BROWSER_MAX_ITEMS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    size_t name_len = strlen(name);
    if (name_len == ASSET_BROWSER_ZERO_SZ || name_len >= ASSET_BROWSER_NAME_MAX_LEN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetBrowserItem *item = &browser->items[browser->item_count];
    memset(item->name, (int)ASSET_BROWSER_ZERO_SZ, ASSET_BROWSER_NAME_MAX_LEN);
    memcpy(item->name, name, name_len);
    item->type = type;
    item->size_bytes = size;
    browser->item_count += ASSET_BROWSER_ONE_SZ;
    return ENGINE_RESULT_OK;
}

size_t editor_asset_browser_get_count(
    const EditorAssetBrowser *browser)
{
    return (browser != NULL) ? browser->item_count : ASSET_BROWSER_ZERO_SZ;
}

const AssetBrowserItem *editor_asset_browser_get_item(
    const EditorAssetBrowser *browser,
    size_t index)
{
    if (browser == NULL || index >= browser->item_count) {
        return NULL;
    }
    return &browser->items[index];
}

const char *editor_asset_browser_get_path(
    const EditorAssetBrowser *browser)
{
    return (browser != NULL) ? browser->current_path : DIR_ROOT_PATH;
}
