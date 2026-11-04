#ifndef UI_UI_TEXT_SHAPER_H
#define UI_UI_TEXT_SHAPER_H

#include "assets/asset_defs.h"
#include "assets/loader_font_atlas.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"
#include "ui/ui_defs.h"

struct UiFontCache;

typedef struct UiTextQuad {
    UiVertex vertices[UI_VERTICES_PER_QUAD];
} UiTextQuad;

typedef struct UiShapedText {
    UiTextQuad *quads;
    uint32_t quad_count;
    uint32_t capacity_quads;
    float bounds_width;
    float bounds_height;
    uint32_t line_count;
    bool is_owned;
} UiShapedText;

ENGINE_NODISCARD EngineResult ui_text_shaper_shape(
    Allocator *allocator,
    const AssetFontAtlas *font,
    StringView text,
    float max_width,
    UiTextAlign align,
    Vec4 color,
    UiShapedText *out_shaped);

ENGINE_NODISCARD EngineResult ui_text_shaper_shape_into_buffer(
    const AssetFontAtlas *font,
    StringView text,
    float max_width,
    UiTextAlign align,
    Vec4 color,
    UiTextQuad *out_quads,
    uint32_t capacity_quads,
    UiShapedText *out_shaped);

ENGINE_NODISCARD EngineResult ui_text_shaper_shape_cached(
    const AssetFontAtlas *font,
    const struct UiFontCache *cache,
    StringView text,
    float max_width,
    UiTextAlign align,
    Vec4 color,
    UiTextQuad *out_quads,
    uint32_t capacity_quads,
    UiShapedText *out_shaped);

EngineResult ui_text_shaper_free(
    Allocator *allocator,
    UiShapedText *shaped);

ENGINE_NODISCARD EngineResult ui_text_shaper_measure(
    const AssetFontAtlas *font,
    StringView text,
    float max_width,
    float *out_width,
    float *out_height);

ENGINE_NODISCARD EngineResult ui_text_shaper_measure_cached(
    const AssetFontAtlas *font,
    const struct UiFontCache *cache,
    StringView text,
    float max_width,
    float *out_width,
    float *out_height);

ENGINE_NODISCARD EngineResult ui_text_shaper_fit_single_line(
    const AssetFontAtlas *font,
    const struct UiFontCache *cache,
    StringView text,
    float max_width,
    StringView *out_fitted);

#endif
