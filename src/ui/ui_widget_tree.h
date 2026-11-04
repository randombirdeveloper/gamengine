#ifndef UI_UI_WIDGET_TREE_H
#define UI_UI_WIDGET_TREE_H

#include "assets/asset_defs.h"
#include "containers/string_intern_defs.h"
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "i18n/i18n_context.h"
#include "memory/allocator.h"
#include "renderer/rhi/rhi_types.h"
#include "ui/ui_defs.h"
#include "ui/ui_text_shaper.h"

typedef struct UiWidget {
    uint32_t index;
    uint32_t parent_index;
    uint32_t children[UI_MAX_CHILDREN];
    uint32_t child_count;
    UiWidgetType type;
    UiTransform transform;
    UiRect computed_rect;
    bool visible;
    bool active;
    bool dirty;
    Vec4 color;
    RhiTextureHandle texture;
    UiNineSlice nine_slice;
    bool is_nine_slice;
    bool has_texture;
    StringId locale_key_id;
    char direct_text[UI_MAX_DIRECT_TEXT_LEN];
    bool has_direct_text;
    I18nFormatParam params[UI_MAX_PARAM_COUNT];
    uint32_t param_count;
    const AssetFontAtlas *font;
    UiTextAlign align;
    float text_scale;
    float requested_wrap_width;
    float requested_rect_height;
    uint32_t dirty_flags;
    uint32_t shaped_font_gen;
    UiShapedText shaped;
    bool is_shadow;
    bool is_binding_text;
} UiWidget;

struct UiFontCache;

typedef struct UiWidgetTree {
    Allocator *allocator;
    I18nContext *i18n;
    uint32_t last_locale_gen;
    const struct UiFontCache *font_cache_primary;
    const struct UiFontCache *font_cache_secondary;
    UiWidget widgets[UI_MAX_WIDGETS];
    UiWidget retained_widgets[UI_MAX_WIDGETS];
    bool retained_claimed[UI_MAX_WIDGETS];
    uint32_t widget_count;
    uint32_t retained_widget_count;
    UiTextQuad *quad_alloc_base;
    UiTextQuad *text_quads;
    UiTextQuad *retained_quads;
    uint32_t text_quads_capacity;
    uint32_t text_quads_count;
    uint32_t last_frame_reshape_count;
    uint32_t total_reshape_count;
} UiWidgetTree;

ENGINE_NODISCARD EngineResult ui_widget_tree_init(
    UiWidgetTree *tree,
    Allocator *allocator,
    I18nContext *i18n);

EngineResult ui_widget_tree_cleanup(
    UiWidgetTree *tree);

void ui_widget_tree_clear(
    UiWidgetTree *tree);

void ui_widget_tree_begin_frame(
    UiWidgetTree *tree);

uint32_t ui_widget_tree_get_last_reshape_count(
    const UiWidgetTree *tree);

void ui_widget_tree_set_font_cache(
    UiWidgetTree *tree,
    const struct UiFontCache *cache);

void ui_widget_tree_set_font_caches(
    UiWidgetTree *tree,
    const struct UiFontCache *primary,
    const struct UiFontCache *secondary);

ENGINE_NODISCARD EngineResult ui_widget_tree_create_panel(
    UiWidgetTree *tree,
    uint32_t parent_idx,
    const UiTransform *transform,
    Vec4 bg_color,
    uint32_t *out_idx);

ENGINE_NODISCARD EngineResult ui_widget_tree_create_nine_slice(
    UiWidgetTree *tree,
    uint32_t parent_idx,
    const UiTransform *transform,
    RhiTextureHandle texture,
    UiNineSlice slice,
    Vec4 color,
    uint32_t *out_idx);

ENGINE_NODISCARD EngineResult ui_widget_tree_create_text(
    UiWidgetTree *tree,
    uint32_t parent_idx,
    const UiTransform *transform,
    StringId key_id,
    const AssetFontAtlas *font,
    Vec4 color,
    UiTextAlign align,
    uint32_t *out_idx);

ENGINE_NODISCARD EngineResult ui_widget_tree_create_text_direct(
    UiWidgetTree *tree,
    uint32_t parent_idx,
    const UiTransform *transform,
    StringView text,
    const AssetFontAtlas *font,
    RhiTextureHandle font_texture,
    Vec4 color,
    UiTextAlign align,
    uint32_t *out_idx);

ENGINE_NODISCARD EngineResult ui_widget_tree_set_text_params(
    UiWidgetTree *tree,
    uint32_t widget_idx,
    const I18nFormatParam *params,
    uint32_t count);

ENGINE_NODISCARD EngineResult ui_widget_tree_set_text_scale(
    UiWidgetTree *tree,
    uint32_t widget_idx,
    float scale);

ENGINE_NODISCARD EngineResult ui_widget_tree_update_layout(
    UiWidgetTree *tree,
    float canvas_w,
    float canvas_h);

ENGINE_NODISCARD EngineResult ui_widget_tree_find_at_point(
    const UiWidgetTree *tree,
    Vec2 pt,
    uint32_t *out_idx);

ENGINE_NODISCARD EngineResult ui_widget_tree_get(
    const UiWidgetTree *tree,
    uint32_t idx,
    const UiWidget **out_widget);

#endif
