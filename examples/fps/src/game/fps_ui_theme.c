#include "game/fps_ui_theme.h"
#include <string.h>
#include "config/config_parser.h"
#include "config/config_schema.h"
#include "core/core_defs.h"

ENGINE_NODISCARD EngineResult fps_ui_theme_default(FpsUiTheme *out_theme)
{
    if (out_theme == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(fps_ui_palette_default(&out_theme->palette));
    out_theme->font_size_primary = FPS_UI_DEFAULT_FS_PRIMARY;
    out_theme->font_size_title = FPS_UI_DEFAULT_FS_TITLE;
    out_theme->font_size_body = FPS_UI_DEFAULT_FS_BODY;
    out_theme->font_size_caption = FPS_UI_DEFAULT_FS_CAPTION;
    out_theme->line_height_factor = FPS_UI_DEFAULT_LH_FACTOR;
    out_theme->text_scale = FPS_UI_DEFAULT_TEXT_SCALE;
    out_theme->margin_compact = FPS_UI_DEFAULT_MARGIN_COMPACT;
    out_theme->margin_hd = FPS_UI_DEFAULT_MARGIN_HD;
    out_theme->margin_fhd = FPS_UI_DEFAULT_MARGIN_FHD;
    out_theme->margin_qhd = FPS_UI_DEFAULT_MARGIN_QHD;
    out_theme->widget_padding = FPS_UI_DEFAULT_WIDGET_PAD;
    out_theme->gap_spacing = FPS_UI_DEFAULT_GAP_SPACING;
    out_theme->compact_max_h = FPS_UI_DEFAULT_COMPACT_MAX_H;
    out_theme->hd_max_h = FPS_UI_DEFAULT_HD_MAX_H;
    out_theme->fhd_max_h = FPS_UI_DEFAULT_FHD_MAX_H;
    return ENGINE_RESULT_OK;
}

static EngineResult read_theme_field(
    const ConfigStore *store, const char *key, double min_v, double max_v, float *out_val)
{
    double val = DOUBLE_ZERO;
    EngineResult res = config_store_get_float64(store, string_view_from_cstr(key), &val);
    if (engine_result_is_error(res) || val < min_v || val > max_v) return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    *out_val = (float)val;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult fps_ui_theme_load(
    VfsContext *vfs, Allocator *allocator, FpsUiTheme *out_theme)
{
    if (out_theme == NULL || allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    engine_result_ignore(fps_ui_theme_default(out_theme));
    if (vfs == NULL) return ENGINE_RESULT_OK;

    ConfigStore *store = NULL;
    EngineResult status = config_store_create(allocator, &store);
    if (status != ENGINE_RESULT_OK) return status;

    status = config_parser_load_vfs(store, vfs, string_view_from_cstr(FPS_UI_CONFIG_URI), allocator);
    if (status != ENGINE_RESULT_OK) {
        engine_result_ignore(config_store_destroy(store));
        return status;
    }

    status = read_theme_field(store, FPS_UI_KEY_FS_PRIMARY, FPS_UI_FS_MIN, FPS_UI_FS_MAX, &out_theme->font_size_primary);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_FS_TITLE, FPS_UI_FS_MIN, FPS_UI_FS_MAX, &out_theme->font_size_title);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_FS_BODY, FPS_UI_FS_MIN, FPS_UI_FS_MAX, &out_theme->font_size_body);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_FS_CAPTION, FPS_UI_FS_MIN, FPS_UI_FS_MAX, &out_theme->font_size_caption);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_LH_FACTOR, FPS_UI_LH_MIN, FPS_UI_LH_MAX, &out_theme->line_height_factor);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_TEXT_SCALE, FPS_UI_SCALE_MIN, FPS_UI_SCALE_MAX, &out_theme->text_scale);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_MARGIN_COMPACT, FPS_UI_MARGIN_MIN, FPS_UI_MARGIN_MAX, &out_theme->margin_compact);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_MARGIN_HD, FPS_UI_MARGIN_MIN, FPS_UI_MARGIN_MAX, &out_theme->margin_hd);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_MARGIN_FHD, FPS_UI_MARGIN_MIN, FPS_UI_MARGIN_MAX, &out_theme->margin_fhd);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_MARGIN_QHD, FPS_UI_MARGIN_MIN, FPS_UI_MARGIN_MAX, &out_theme->margin_qhd);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_WIDGET_PAD, FPS_UI_PAD_MIN, FPS_UI_PAD_MAX, &out_theme->widget_padding);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_GAP_SPACING, FPS_UI_SPACING_MIN, FPS_UI_SPACING_MAX, &out_theme->gap_spacing);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_COMPACT_MAX_H, FPS_UI_H_MIN, FPS_UI_H_MAX, &out_theme->compact_max_h);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_HD_MAX_H, FPS_UI_H_MIN, FPS_UI_H_MAX, &out_theme->hd_max_h);
    if (engine_result_is_ok(status)) status = read_theme_field(store, FPS_UI_KEY_FHD_MAX_H, FPS_UI_H_MIN, FPS_UI_H_MAX, &out_theme->fhd_max_h);

    if (status == ENGINE_RESULT_OK) { status = fps_ui_palette_load(store, &out_theme->palette); }
    engine_result_ignore(config_store_destroy(store));
    return status;
}

uint32_t fps_ui_theme_resolve_profile(const FpsUiTheme *theme, float screen_h)
{
    float c_max = theme != NULL ? theme->compact_max_h : FPS_UI_DEFAULT_COMPACT_MAX_H;
    float h_max = theme != NULL ? theme->hd_max_h : FPS_UI_DEFAULT_HD_MAX_H;
    float f_max = theme != NULL ? theme->fhd_max_h : FPS_UI_DEFAULT_FHD_MAX_H;

    if (screen_h <= c_max) return FPS_UI_PROFILE_COMPACT;
    if (screen_h <= h_max) return FPS_UI_PROFILE_HD;
    if (screen_h <= f_max) return FPS_UI_PROFILE_FHD;
    return FPS_UI_PROFILE_QHD;
}

float fps_ui_theme_get_margin(const FpsUiTheme *theme, uint32_t profile)
{
    if (theme == NULL) return FPS_UI_DEFAULT_MARGIN_FHD;
    switch (profile) {
        case FPS_UI_PROFILE_COMPACT: return theme->margin_compact;
        case FPS_UI_PROFILE_HD: return theme->margin_hd;
        case FPS_UI_PROFILE_FHD: return theme->margin_fhd;
        case FPS_UI_PROFILE_QHD: return theme->margin_qhd;
        default: return theme->margin_fhd;
    }
}

float fps_ui_theme_get_scale(const FpsUiTheme *theme, uint32_t profile)
{
    float base_scale = FPS_UI_PROFILE_SCALE_FHD;
    switch (profile) {
        case FPS_UI_PROFILE_COMPACT: base_scale = FPS_UI_PROFILE_SCALE_COMPACT; break;
        case FPS_UI_PROFILE_HD: base_scale = FPS_UI_PROFILE_SCALE_HD; break;
        case FPS_UI_PROFILE_FHD: base_scale = FPS_UI_PROFILE_SCALE_FHD; break;
        case FPS_UI_PROFILE_QHD: base_scale = FPS_UI_PROFILE_SCALE_QHD; break;
        default: base_scale = FPS_UI_PROFILE_SCALE_FHD; break;
    }
    float factor = theme != NULL ? theme->text_scale : FPS_UI_DEFAULT_TEXT_SCALE;
    return base_scale * factor;
}
