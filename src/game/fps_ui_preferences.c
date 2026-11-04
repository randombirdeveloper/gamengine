#include "game/fps_ui_preferences.h"
#include <stdio.h>
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"

EngineResult fps_ui_menu_prefs_default(FpsMenuPreferences *prefs)
{
    if (prefs == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(prefs, (int)FPS_MENU_U32_ZERO, sizeof(*prefs));
    prefs->version = FPS_MENU_PREFS_VERSION;
    snprintf(prefs->locale, sizeof(prefs->locale), FPS_MENU_FMT_STR, FPS_MENU_DEFAULT_LOCALE);
    prefs->text_scale = FPS_MENU_DEFAULT_SCALE;
    return ENGINE_RESULT_OK;
}

static EngineResult load_fields(FpsMenuPreferences *prefs, const ConfigStore *store)
{
    int64_t version = (int64_t)FPS_MENU_U32_ZERO;
    StringView locale = {0};
    double scale = (double)FPS_MENU_F32_ZERO;
    bool reduced_motion = false;
    EngineResult result = config_store_get_int64(store, string_view_from_cstr(FPS_MENU_KEY_VERSION), &version);
    if (engine_result_is_error(result) || version != (int64_t)FPS_MENU_PREFS_VERSION) return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    result = config_store_get_string(store, string_view_from_cstr(FPS_MENU_KEY_LOCALE), &locale);
    bool valid_locale = string_view_equals(locale, string_view_from_cstr(FPS_MENU_LOCALE_TR))
        || string_view_equals(locale, string_view_from_cstr(FPS_MENU_LOCALE_EN));
    if (engine_result_is_error(result) || locale.length_bytes == SIZE_ZERO
        || locale.length_bytes >= FPS_MENU_LOCALE_CAP || !valid_locale) return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    result = config_store_get_float64(store, string_view_from_cstr(FPS_MENU_KEY_SCALE), &scale);
    if (engine_result_is_error(result) || scale < (double)FPS_MENU_SCALE_MIN
        || scale > (double)FPS_MENU_SCALE_MAX) return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    result = config_store_get_bool(store, string_view_from_cstr(FPS_MENU_KEY_MOTION), &reduced_motion);
    if (engine_result_is_error(result)) return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    prefs->version = (uint32_t)version;
    memcpy(prefs->locale, locale.bytes, locale.length_bytes);
    prefs->locale[locale.length_bytes] = FPS_MENU_CHAR_NULL;
    prefs->text_scale = (float)scale;
    prefs->reduced_motion = reduced_motion;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_menu_prefs_load(
    FpsMenuPreferences *prefs, VfsContext *vfs, const char *uri, Allocator *scratch)
{
    if (prefs == NULL || vfs == NULL || uri == NULL || scratch == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult result = fps_ui_menu_prefs_default(prefs);
    ConfigStore *store = NULL;
    if (engine_result_is_ok(result)) result = config_store_create(scratch, &store);
    if (engine_result_is_ok(result)) {
        result = config_parser_load_vfs(store, vfs, string_view_from_cstr(uri), scratch);
    }
    if (result == ENGINE_RESULT_ERR_NOT_FOUND || result == ENGINE_RESULT_ERR_VFS_MOUNT_NOT_FOUND) {
        result = ENGINE_RESULT_OK;
    }
    else if (engine_result_is_ok(result)) result = load_fields(prefs, store);
    if (store != NULL) engine_result_ignore(config_store_destroy(store));
    return result;
}

EngineResult fps_ui_menu_prefs_save(
    const FpsMenuPreferences *prefs, VfsContext *vfs, const char *uri)
{
    if (prefs == NULL || vfs == NULL || uri == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    char buffer[FPS_MENU_PREFS_BUF_CAP] = {0};
    snprintf(buffer, sizeof(buffer), FPS_MENU_PREFS_FMT, (long long)prefs->version,
        prefs->locale, (double)prefs->text_scale,
        prefs->reduced_motion ? FPS_MENU_STR_TRUE : FPS_MENU_STR_FALSE);
    return vfs_context_write_atomic(vfs, string_view_from_cstr(uri),
        (ByteSpan){ (const uint8_t *)buffer, strlen(buffer) });
}
