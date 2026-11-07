#include "game/fps_settings_store.h"
#include <stdio.h>
#include <string.h>
#include "config/config_parser.h"
#include "config/config_store.h"
#include "core/core_defs.h"

static EngineResult read_general_fields(FpsGeneralSettings *g, const ConfigStore *store)
{
    StringView loc = {0};
    double scale = DOUBLE_ZERO;
    bool bval = false;
    if (config_store_get_string(store, string_view_from_cstr(FPS_SETTINGS_KEY_LOCALE), &loc) == ENGINE_RESULT_OK) {
        if (loc.length_bytes > SIZE_ZERO && loc.length_bytes < FPS_SETTINGS_LOCALE_CAP) {
            memcpy(g->locale, loc.bytes, loc.length_bytes);
            g->locale[loc.length_bytes] = CHAR_NULL_TERMINATOR;
        }
    }
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_SCALE), &scale) == ENGINE_RESULT_OK) {
        g->text_scale = (float)scale;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_SHOW_FPS), &bval) == ENGINE_RESULT_OK) {
        g->show_fps = bval;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_SHOW_DEBUG), &bval) == ENGINE_RESULT_OK) {
        g->show_debug = bval;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_REDUCED_MOTION), &bval) == ENGINE_RESULT_OK) {
        g->reduced_motion = bval;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_SCREEN_SHAKE), &bval) == ENGINE_RESULT_OK) {
        g->screen_shake = bval;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_REDUCED_SCARES), &bval) == ENGINE_RESULT_OK) {
        g->reduced_scares = bval;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult read_graphics_fields(FpsGraphicsSettings *gr, const ConfigStore *store)
{
    int64_t ival = I32_ZERO;
    double dval = DOUBLE_ZERO;
    bool bval = false;
    if (config_store_get_int64(store, string_view_from_cstr(FPS_SETTINGS_KEY_DISPLAY_MODE), &ival) == ENGINE_RESULT_OK) {
        gr->display_mode = (PlatformDisplayMode)ival;
    }
    if (config_store_get_int64(store, string_view_from_cstr(FPS_SETTINGS_KEY_WIDTH), &ival) == ENGINE_RESULT_OK) {
        gr->width = (uint32_t)ival;
    }
    if (config_store_get_int64(store, string_view_from_cstr(FPS_SETTINGS_KEY_HEIGHT), &ival) == ENGINE_RESULT_OK) {
        gr->height = (uint32_t)ival;
    }
    if (config_store_get_bool(store, string_view_from_cstr(FPS_SETTINGS_KEY_VSYNC), &bval) == ENGINE_RESULT_OK) {
        gr->vsync = bval;
    }
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_FOV), &dval) == ENGINE_RESULT_OK) {
        gr->fov_degrees = (float)dval;
    }
    if (config_store_get_int64(store, string_view_from_cstr(FPS_SETTINGS_KEY_FPS_LIMIT), &ival) == ENGINE_RESULT_OK) {
        gr->fps_limit = (uint32_t)ival;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult read_audio_fields(FpsAudioSettings *a, const ConfigStore *store)
{
    double dval = DOUBLE_ZERO;
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_MASTER_VOL), &dval) == ENGINE_RESULT_OK) {
        a->master_volume = (float)dval;
    }
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_MUSIC_VOL), &dval) == ENGINE_RESULT_OK) {
        a->music_volume = (float)dval;
    }
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_SFX_VOL), &dval) == ENGINE_RESULT_OK) {
        a->sfx_volume = (float)dval;
    }
    if (config_store_get_float64(store, string_view_from_cstr(FPS_SETTINGS_KEY_UI_VOL), &dval) == ENGINE_RESULT_OK) {
        a->ui_volume = (float)dval;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult parse_uri(FpsSettings *out_settings, VfsContext *vfs, const char *uri, Allocator *scratch)
{
    ConfigStore *store = NULL;
    EngineResult status = config_store_create(scratch, &store);
    if (status != ENGINE_RESULT_OK) return status;
    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(uri), scratch);
    if (status == ENGINE_RESULT_OK) {
        read_general_fields(&out_settings->general, store);
        read_graphics_fields(&out_settings->graphics, store);
        read_audio_fields(&out_settings->audio, store);
    }
    engine_result_ignore(config_store_destroy(store));
    return status;
}

EngineResult fps_settings_store_load(FpsSettings *out_settings, VfsContext *vfs, Allocator *scratch)
{
    if (out_settings == NULL || vfs == NULL || scratch == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult status = fps_settings_default(out_settings);
    if (status != ENGINE_RESULT_OK) return status;

    EngineResult user_status = parse_uri(out_settings, vfs, FPS_SETTINGS_URI_USER, scratch);
    if (user_status != ENGINE_RESULT_OK) {
        user_status = parse_uri(out_settings, vfs, FPS_SETTINGS_URI_DEFAULT, scratch);
    }
    return (user_status == ENGINE_RESULT_OK || user_status == ENGINE_RESULT_ERR_NOT_FOUND) ? ENGINE_RESULT_OK : user_status;
}

EngineResult fps_settings_store_save(const FpsSettings *s, VfsContext *vfs)
{
    if (s == NULL || vfs == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    char buf[FPS_SETTINGS_BUFFER_CAP] = {0};
    int len = snprintf(
        buf, sizeof(buf), FPS_SETTINGS_SAVE_FMT,
        s->general.locale, (double)s->general.text_scale,
        s->general.show_fps ? FPS_SETTINGS_STR_TRUE : FPS_SETTINGS_STR_FALSE,
        s->general.show_debug ? FPS_SETTINGS_STR_TRUE : FPS_SETTINGS_STR_FALSE,
        s->general.reduced_motion ? FPS_SETTINGS_STR_TRUE : FPS_SETTINGS_STR_FALSE,
        s->general.screen_shake ? FPS_SETTINGS_STR_TRUE : FPS_SETTINGS_STR_FALSE,
        (uint32_t)s->graphics.display_mode,
        s->graphics.width, s->graphics.height,
        s->graphics.vsync ? FPS_SETTINGS_STR_TRUE : FPS_SETTINGS_STR_FALSE,
        (double)s->graphics.fov_degrees, s->graphics.fps_limit,
        (double)s->audio.master_volume, (double)s->audio.music_volume,
        (double)s->audio.sfx_volume, (double)s->audio.ui_volume);
    if (len <= (int)INDEX_FIRST || (size_t)len >= sizeof(buf)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    return vfs_context_write_atomic(
        vfs, string_view_from_cstr(FPS_SETTINGS_URI_USER),
        (ByteSpan){ (const uint8_t *)buf, (size_t)len });
}
