#include "ui/ui_text_shaper.h"
#include <string.h>
#include "i18n/i18n_utf8.h"

static void ui_shaper_apply_alignment(
    UiTextQuad *quads,
    uint32_t start_idx,
    uint32_t end_idx,
    float line_width,
    float target_width,
    UiTextAlign align)
{
    if (align == UI_TEXT_ALIGN_LEFT || line_width >= target_width) {
        return;
    }
    float offset_x = UI_FLOAT_ZERO;
    if (align == UI_TEXT_ALIGN_CENTER) {
        offset_x = (target_width - line_width) * UI_FLOAT_HALF;
    } else if (align == UI_TEXT_ALIGN_RIGHT) {
        offset_x = target_width - line_width;
    }
    for (uint32_t i = start_idx; i < end_idx; ++i) {
        for (uint32_t v = UI_U32_ZERO; v < UI_VERTICES_PER_QUAD; ++v) {
            quads[i].vertices[v].position.x += offset_x;
        }
    }
}

ENGINE_NODISCARD EngineResult ui_text_shaper_measure(
    const AssetFontAtlas *font,
    StringView text,
    float max_width,
    float *out_width,
    float *out_height)
{
    if (font == NULL || out_width == NULL || out_height == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float cur_x = UI_FLOAT_ZERO;
    float max_x = UI_FLOAT_ZERO;
    float line_h = font->font_size;
    uint32_t lines = text.length_bytes > UI_U32_ZERO ? UI_U32_ONE : UI_U32_ZERO;
    size_t offset = UI_U32_ZERO;

    while (offset < text.length_bytes) {
        uint32_t cp = UI_U32_ZERO;
        EngineResult res = i18n_utf8_decode_next(text, &offset, &cp);
        if (engine_result_is_error(res)) {
            return res;
        }
        if (cp == UI_NEWLINE_CODEPOINT) {
            if (cur_x > max_x) max_x = cur_x;
            cur_x = UI_FLOAT_ZERO;
            lines += UI_U32_ONE;
            continue;
        }
        GlyphMetric metric = {0};
        res = asset_font_atlas_find_glyph(font, cp, &metric);
        if (engine_result_is_error(res)) {
            continue;
        }
        if (max_width > UI_FLOAT_ZERO && (cur_x + metric.advance_x) > max_width && cur_x > UI_FLOAT_ZERO) {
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

ENGINE_NODISCARD EngineResult ui_text_shaper_shape(
    Allocator *allocator,
    const AssetFontAtlas *font,
    StringView text,
    float max_width,
    UiTextAlign align,
    Vec4 color,
    UiShapedText *out_shaped)
{
    if (allocator == NULL || font == NULL || out_shaped == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(out_shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
    if (text.length_bytes == UI_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    size_t cp_count = UI_U32_ZERO;
    EngineResult res = i18n_utf8_count_codepoints(text, &cp_count);
    if (engine_result_is_error(res)) {
        return res;
    }
    if (cp_count == UI_U32_ZERO) {
        return ENGINE_RESULT_OK;
    }

    size_t alloc_bytes = cp_count * sizeof(UiTextQuad);
    res = allocator_alloc(allocator, alloc_bytes, UI_ALIGN_VERTEX, (void **)&out_shaped->quads);
    if (engine_result_is_error(res)) {
        return res;
    }

    float measured_w = UI_FLOAT_ZERO;
    float measured_h = UI_FLOAT_ZERO;
    res = ui_text_shaper_measure(font, text, max_width, &measured_w, &measured_h);
    if (engine_result_is_error(res)) {
        engine_result_ignore(allocator_free(allocator, out_shaped->quads, alloc_bytes));
        out_shaped->quads = NULL;
        return res;
    }
    float target_width = (max_width > UI_FLOAT_ZERO) ? max_width : measured_w;

    float cur_x = UI_FLOAT_ZERO;
    float cur_y = UI_FLOAT_ZERO;
    float line_h = font->font_size;
    uint32_t line_start = UI_U32_ZERO;
    uint32_t quad_idx = UI_U32_ZERO;
    uint32_t line_count = UI_U32_ONE;
    size_t offset = UI_U32_ZERO;

    while (offset < text.length_bytes) {
        uint32_t cp = UI_U32_ZERO;
        res = i18n_utf8_decode_next(text, &offset, &cp);
        if (engine_result_is_error(res)) {
            engine_result_ignore(allocator_free(allocator, out_shaped->quads, alloc_bytes));
            out_shaped->quads = NULL;
            return res;
        }
        if (cp == UI_NEWLINE_CODEPOINT) {
            ui_shaper_apply_alignment(out_shaped->quads, line_start, quad_idx, cur_x, target_width, align);
            cur_x = UI_FLOAT_ZERO;
            cur_y += line_h;
            line_start = quad_idx;
            line_count += UI_U32_ONE;
            continue;
        }
        GlyphMetric m = {0};
        res = asset_font_atlas_find_glyph(font, cp, &m);
        if (engine_result_is_error(res)) {
            continue;
        }
        if (max_width > UI_FLOAT_ZERO && (cur_x + m.advance_x) > max_width && cur_x > UI_FLOAT_ZERO) {
            ui_shaper_apply_alignment(out_shaped->quads, line_start, quad_idx, cur_x, target_width, align);
            cur_x = UI_FLOAT_ZERO;
            cur_y += line_h;
            line_start = quad_idx;
            line_count += UI_U32_ONE;
        }

        if (m.width > UI_FLOAT_ZERO && m.height > UI_FLOAT_ZERO) {
            float x0 = cur_x + m.bearing_x;
            float y0 = cur_y + (line_h - m.bearing_y);
            float x1 = x0 + m.width;
            float y1 = y0 + m.height;

            UiTextQuad *q = &out_shaped->quads[quad_idx];
            q->vertices[UI_CORNER_0] = (UiVertex){ vec2_create(x0, y0), vec2_create(m.uv_min_x, m.uv_min_y), color };
            q->vertices[UI_CORNER_1] = (UiVertex){ vec2_create(x1, y0), vec2_create(m.uv_max_x, m.uv_min_y), color };
            q->vertices[UI_CORNER_2] = (UiVertex){ vec2_create(x1, y1), vec2_create(m.uv_max_x, m.uv_max_y), color };
            q->vertices[UI_CORNER_3] = (UiVertex){ vec2_create(x0, y1), vec2_create(m.uv_min_x, m.uv_max_y), color };
            quad_idx += UI_U32_ONE;
        }
        cur_x += m.advance_x;
    }
    ui_shaper_apply_alignment(out_shaped->quads, line_start, quad_idx, cur_x, target_width, align);

    out_shaped->quad_count = quad_idx;
    out_shaped->capacity_quads = (uint32_t)cp_count;
    out_shaped->bounds_width = measured_w;
    out_shaped->bounds_height = measured_h;
    out_shaped->line_count = line_count;
    return ENGINE_RESULT_OK;
}

EngineResult ui_text_shaper_free(
    Allocator *allocator,
    UiShapedText *shaped)
{
    if (allocator == NULL || shaped == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (shaped->quads != NULL && shaped->capacity_quads > UI_U32_ZERO) {
        size_t bytes = (size_t)shaped->capacity_quads * sizeof(UiTextQuad);
        engine_result_ignore(allocator_free(allocator, shaped->quads, bytes));
    }
    memset(shaped, (int)UI_U32_ZERO, sizeof(UiShapedText));
    return ENGINE_RESULT_OK;
}
