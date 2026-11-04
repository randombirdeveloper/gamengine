#include "ui/ui_text_shaper.h"
#include <string.h>
#include "i18n/i18n_utf8.h"
#include "ui/ui_font_cache.h"

static EngineResult find_glyph(
    const AssetFontAtlas *font, const UiFontCache *cache, uint32_t cp, GlyphMetric *out_m)
{
    if (cache != NULL && cache->is_valid && cache->font == font) {
        if (ui_font_cache_find_glyph(cache, cp, cache->font_generation, cache->locale_generation, out_m) == ENGINE_RESULT_OK) {
            return ENGINE_RESULT_OK;
        }
    }
    return asset_font_atlas_find_glyph(font, cp, out_m);
}

static void ui_shaper_apply_alignment(
    UiTextQuad *quads, uint32_t start_idx, uint32_t end_idx, float line_width, float target_width, UiTextAlign align)
{
    if (align == UI_TEXT_ALIGN_LEFT || line_width >= target_width || quads == NULL) return;
    float offset_x = (align == UI_TEXT_ALIGN_CENTER) ? ((target_width - line_width) * UI_FLOAT_HALF) : (target_width - line_width);
    for (uint32_t i = start_idx; i < end_idx; ++i) {
        for (uint32_t v = UI_U32_ZERO; v < UI_VERTICES_PER_QUAD; ++v) {
            quads[i].vertices[v].position.x += offset_x;
        }
    }
}

static float peek_word_width(
    const AssetFontAtlas *font, const UiFontCache *cache, StringView text, size_t offset)
{
    float width = UI_FLOAT_ZERO;
    while (offset < text.length_bytes) {
        uint32_t cp = UI_U32_ZERO;
        size_t next_offset = offset;
        EngineResult res = i18n_utf8_decode_next(text, &next_offset, &cp);
        if (engine_result_is_error(res) || cp == UI_SPACE_CODEPOINT || cp == UI_NEWLINE_CODEPOINT) break;
        GlyphMetric m = {0};
        if (find_glyph(font, cache, cp, &m) == ENGINE_RESULT_OK) width += m.advance_x;
        offset = next_offset;
    }
    return width;
}

ENGINE_NODISCARD EngineResult ui_text_shaper_measure_cached(
    const AssetFontAtlas *font, const struct UiFontCache *cache, StringView text,
    float max_width, float *out_width, float *out_height)
{
    if (font == NULL || out_width == NULL || out_height == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    float cur_x = UI_FLOAT_ZERO, max_x = UI_FLOAT_ZERO, line_h = font->font_size;
    uint32_t lines = text.length_bytes > UI_U32_ZERO ? UI_U32_ONE : UI_U32_ZERO;
    size_t offset = UI_U32_ZERO;
    bool in_word = false;

    while (offset < text.length_bytes) {
        if (!in_word) {
            size_t peek_off = offset;
            uint32_t next_cp = UI_U32_ZERO;
            EngineResult peek_res = i18n_utf8_decode_next(text, &peek_off, &next_cp);
            if (!engine_result_is_error(peek_res) && next_cp != UI_SPACE_CODEPOINT && next_cp != UI_NEWLINE_CODEPOINT) {
                float word_w = peek_word_width(font, cache, text, offset);
                if (max_width > UI_FLOAT_ZERO && cur_x > UI_FLOAT_ZERO && (cur_x + word_w) > max_width) {
                    if (cur_x > max_x) max_x = cur_x;
                    cur_x = UI_FLOAT_ZERO;
                    lines += UI_U32_ONE;
                }
            }
        }
        uint32_t cp = UI_U32_ZERO;
        EngineResult res = i18n_utf8_decode_next(text, &offset, &cp);
        if (engine_result_is_error(res)) return res;
        if (cp == UI_NEWLINE_CODEPOINT) {
            if (cur_x > max_x) max_x = cur_x;
            cur_x = UI_FLOAT_ZERO;
            lines += UI_U32_ONE;
            in_word = false;
            continue;
        }
        if (cp == UI_SPACE_CODEPOINT) {
            GlyphMetric sp = {0};
            if (find_glyph(font, cache, cp, &sp) == ENGINE_RESULT_OK && cur_x > UI_FLOAT_ZERO) cur_x += sp.advance_x;
            in_word = false;
            continue;
        }
        in_word = true;
        GlyphMetric metric = {0};
        res = find_glyph(font, cache, cp, &metric);
        if (engine_result_is_error(res)) continue;
        if (max_width > UI_FLOAT_ZERO && cur_x > UI_FLOAT_ZERO && (cur_x + metric.advance_x) > max_width) {
            if (cur_x > max_x) max_x = cur_x;
            cur_x = UI_FLOAT_ZERO;
            lines += UI_U32_ONE;
        }
        cur_x += metric.advance_x;
    }
    if (cur_x > max_x) max_x = cur_x;
    *out_width = max_x;
    *out_height = (float)lines * line_h;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_text_shaper_measure(
    const AssetFontAtlas *font, StringView text, float max_width, float *out_width, float *out_height)
{
    return ui_text_shaper_measure_cached(font, NULL, text, max_width, out_width, out_height);
}

ENGINE_NODISCARD EngineResult ui_text_shaper_fit_single_line(
    const AssetFontAtlas *font, const struct UiFontCache *cache,
    StringView text, float max_width, StringView *out_fitted)
{
    if (font == NULL || out_fitted == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_fitted = text;
    if (max_width <= UI_FLOAT_ZERO || text.length_bytes == UI_U32_ZERO) return ENGINE_RESULT_OK;
    float cur_x = UI_FLOAT_ZERO;
    size_t offset = UI_U32_ZERO;
    while (offset < text.length_bytes) {
        size_t next_offset = offset;
        uint32_t cp = UI_U32_ZERO;
        EngineResult res = i18n_utf8_decode_next(text, &next_offset, &cp);
        if (engine_result_is_error(res)) return res;
        if (cp == UI_NEWLINE_CODEPOINT) break;
        GlyphMetric m = {0};
        if (find_glyph(font, cache, cp, &m) == ENGINE_RESULT_OK) {
            float x0 = cur_x + m.bearing_x;
            if (x0 < UI_FLOAT_ZERO) x0 = UI_FLOAT_ZERO;
            float right_edge = cur_x + m.advance_x;
            if (m.width > UI_FLOAT_ZERO && (x0 + m.width) > right_edge) right_edge = x0 + m.width;
            if (right_edge > max_width) break;
            cur_x += m.advance_x;
        }
        offset = next_offset;
    }
    *out_fitted = string_view_from_parts(text.bytes, offset);
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_text_shaper_shape_cached(
    const AssetFontAtlas *font, const struct UiFontCache *cache, StringView text,
    float max_width, UiTextAlign align, Vec4 color, UiTextQuad *out_quads,
    uint32_t capacity_quads, UiShapedText *out_shaped)
{
    if (font == NULL || out_shaped == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(out_shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
    if (text.length_bytes == UI_U32_ZERO) return ENGINE_RESULT_OK;

    float measured_w = UI_FLOAT_ZERO, measured_h = UI_FLOAT_ZERO;
    EngineResult res = ui_text_shaper_measure_cached(font, cache, text, max_width, &measured_w, &measured_h);
    if (engine_result_is_error(res)) return res;

    float target_width = (max_width > UI_FLOAT_ZERO) ? max_width : measured_w;
    float cur_x = UI_FLOAT_ZERO, cur_y = UI_FLOAT_ZERO, line_h = font->font_size;
    uint32_t line_start = UI_U32_ZERO, quad_idx = UI_U32_ZERO;
    uint32_t line_count = text.length_bytes > UI_U32_ZERO ? UI_U32_ONE : UI_U32_ZERO;
    size_t offset = UI_U32_ZERO;
    bool in_word = false;

    while (offset < text.length_bytes) {
        if (!in_word) {
            size_t peek_off = offset;
            uint32_t next_cp = UI_U32_ZERO;
            EngineResult peek_res = i18n_utf8_decode_next(text, &peek_off, &next_cp);
            if (!engine_result_is_error(peek_res) && next_cp != UI_SPACE_CODEPOINT && next_cp != UI_NEWLINE_CODEPOINT) {
                float word_w = peek_word_width(font, cache, text, offset);
                if (max_width > UI_FLOAT_ZERO && cur_x > UI_FLOAT_ZERO && (cur_x + word_w) > max_width) {
                    ui_shaper_apply_alignment(out_quads, line_start, quad_idx, cur_x, target_width, align);
                    cur_x = UI_FLOAT_ZERO;
                    cur_y += line_h;
                    line_start = quad_idx;
                    line_count += UI_U32_ONE;
                }
            }
        }
        uint32_t cp = UI_U32_ZERO;
        res = i18n_utf8_decode_next(text, &offset, &cp);
        if (engine_result_is_error(res)) return res;
        if (cp == UI_NEWLINE_CODEPOINT) {
            ui_shaper_apply_alignment(out_quads, line_start, quad_idx, cur_x, target_width, align);
            cur_x = UI_FLOAT_ZERO;
            cur_y += line_h;
            line_start = quad_idx;
            line_count += UI_U32_ONE;
            in_word = false;
            continue;
        }
        if (cp == UI_SPACE_CODEPOINT) {
            GlyphMetric sp = {0};
            if (find_glyph(font, cache, cp, &sp) == ENGINE_RESULT_OK && cur_x > UI_FLOAT_ZERO) cur_x += sp.advance_x;
            in_word = false;
            continue;
        }
        in_word = true;
        GlyphMetric m = {0};
        res = find_glyph(font, cache, cp, &m);
        if (engine_result_is_error(res)) continue;
        if (max_width > UI_FLOAT_ZERO && cur_x > UI_FLOAT_ZERO && (cur_x + m.advance_x) > max_width) {
            ui_shaper_apply_alignment(out_quads, line_start, quad_idx, cur_x, target_width, align);
            cur_x = UI_FLOAT_ZERO;
            cur_y += line_h;
            line_start = quad_idx;
            line_count += UI_U32_ONE;
        }
        if (m.width > UI_FLOAT_ZERO && m.height > UI_FLOAT_ZERO) {
            if (out_quads == NULL || quad_idx >= capacity_quads) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
            {
                float x0 = cur_x + m.bearing_x;
                if (x0 < UI_FLOAT_ZERO) x0 = UI_FLOAT_ZERO;
                float y0 = cur_y + (line_h - m.bearing_y);
                if (y0 < cur_y) y0 = cur_y;
                float x1 = x0 + m.width, y1 = y0 + m.height;
                UiTextQuad *q = &out_quads[quad_idx];
                q->vertices[UI_CORNER_0] = (UiVertex){ vec2_create(x0, y0), vec2_create(m.uv_min_x, m.uv_min_y), color };
                q->vertices[UI_CORNER_1] = (UiVertex){ vec2_create(x1, y0), vec2_create(m.uv_max_x, m.uv_min_y), color };
                q->vertices[UI_CORNER_2] = (UiVertex){ vec2_create(x1, y1), vec2_create(m.uv_max_x, m.uv_max_y), color };
                q->vertices[UI_CORNER_3] = (UiVertex){ vec2_create(x0, y1), vec2_create(m.uv_min_x, m.uv_max_y), color };
            }
            quad_idx += UI_U32_ONE;
        }
        cur_x += m.advance_x;
    }
    ui_shaper_apply_alignment(out_quads, line_start, quad_idx, cur_x, target_width, align);

    out_shaped->quads = out_quads;
    out_shaped->quad_count = quad_idx;
    out_shaped->capacity_quads = capacity_quads;
    out_shaped->bounds_width = measured_w;
    out_shaped->bounds_height = measured_h;
    out_shaped->line_count = line_count;
    out_shaped->is_owned = false;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_text_shaper_shape_into_buffer(
    const AssetFontAtlas *font, StringView text, float max_width, UiTextAlign align,
    Vec4 color, UiTextQuad *out_quads, uint32_t capacity_quads, UiShapedText *out_shaped)
{
    return ui_text_shaper_shape_cached(font, NULL, text, max_width, align, color, out_quads, capacity_quads, out_shaped);
}

ENGINE_NODISCARD EngineResult ui_text_shaper_shape(
    Allocator *allocator, const AssetFontAtlas *font, StringView text,
    float max_width, UiTextAlign align, Vec4 color, UiShapedText *out_shaped)
{
    if (allocator == NULL || font == NULL || out_shaped == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(out_shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
    if (text.length_bytes == UI_U32_ZERO) return ENGINE_RESULT_OK;

    size_t cp_count = UI_U32_ZERO;
    EngineResult res = i18n_utf8_count_codepoints(text, &cp_count);
    if (engine_result_is_error(res) || cp_count == UI_U32_ZERO) return res;

    size_t alloc_bytes = cp_count * sizeof(UiTextQuad);
    UiTextQuad *quads = NULL;
    res = allocator_alloc(allocator, alloc_bytes, UI_ALIGN_VERTEX, (void **)&quads);
    if (engine_result_is_error(res)) return res;

    res = ui_text_shaper_shape_cached(font, NULL, text, max_width, align, color, quads, (uint32_t)cp_count, out_shaped);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, quads, alloc_bytes));
        memset(out_shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
        return res;
    }
    out_shaped->is_owned = true;
    return ENGINE_RESULT_OK;
}

EngineResult ui_text_shaper_free(Allocator *allocator, UiShapedText *shaped)
{
    if (allocator == NULL || shaped == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (shaped->is_owned && shaped->quads != NULL && shaped->capacity_quads > UI_U32_ZERO) {
        size_t bytes = (size_t)shaped->capacity_quads * sizeof(UiTextQuad);
        engine_result_ignore(allocator_free(allocator, shaped->quads, bytes));
    }
    memset(shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
    return ENGINE_RESULT_OK;
}
