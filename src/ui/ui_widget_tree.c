#include "ui/ui_widget_tree.h"
#include <string.h>
#include "memory/linear_arena.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_layout.h"
#include "ui/ui_widget_text_layout.h"

ENGINE_NODISCARD EngineResult ui_widget_tree_init(
    UiWidgetTree *tree, Allocator *allocator, I18nContext *i18n)
{
    if (tree == NULL || allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(tree, (int)UI_U32_ZERO, sizeof(UiWidgetTree));
    tree->allocator = allocator;
    tree->i18n = i18n;
    tree->last_locale_gen = i18n != NULL ? i18n_locale_generation(i18n) : UI_U32_ZERO;
    tree->text_quads_capacity = UI_MAX_TEXT_QUADS;
    size_t qbytes = (size_t)UI_MAX_TEXT_QUADS * (size_t)UI_U32_TWO * sizeof(UiTextQuad);
    EngineResult qres = allocator_alloc(allocator, qbytes, UI_ALIGN_VERTEX, (void **)&tree->quad_alloc_base);
    if (engine_result_is_error(qres)) {
        tree->text_quads_capacity = UI_U32_ZERO;
        return qres;
    }
    tree->text_quads = tree->quad_alloc_base;
    tree->retained_quads = tree->quad_alloc_base + UI_MAX_TEXT_QUADS;
    return ENGINE_RESULT_OK;
}

EngineResult ui_widget_tree_cleanup(UiWidgetTree *tree)
{
    if (tree == NULL || tree->allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        if (tree->widgets[i].type == UI_WIDGET_TYPE_TEXT && tree->widgets[i].shaped.is_owned) {
            engine_result_ignore(ui_text_shaper_free(tree->allocator, &tree->widgets[i].shaped));
        }
    }
    if (tree->quad_alloc_base != NULL && tree->text_quads_capacity > UI_U32_ZERO) {
        size_t qbytes = (size_t)tree->text_quads_capacity * (size_t)UI_U32_TWO * sizeof(UiTextQuad);
        engine_result_ignore(allocator_free(tree->allocator, tree->quad_alloc_base, qbytes));
    }
    memset(tree, (int)UI_U32_ZERO, sizeof(UiWidgetTree));
    return ENGINE_RESULT_OK;
}

void ui_widget_tree_clear(UiWidgetTree *tree)
{
    if (tree == NULL) return;
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        if (tree->widgets[i].type == UI_WIDGET_TYPE_TEXT && tree->widgets[i].shaped.is_owned) {
            engine_result_ignore(ui_text_shaper_free(tree->allocator, &tree->widgets[i].shaped));
        }
    }
    tree->widget_count = UI_U32_ZERO;
    tree->retained_widget_count = UI_U32_ZERO;
    tree->text_quads_count = UI_U32_ZERO;
    tree->last_frame_reshape_count = UI_U32_ZERO;
}

void ui_widget_tree_begin_frame(UiWidgetTree *tree)
{
    if (tree == NULL) return;
    if (tree->widget_count > UI_U32_ZERO) {
        memcpy(tree->retained_widgets, tree->widgets, (size_t)tree->widget_count * sizeof(UiWidget));
        memset(tree->retained_claimed, (int)UI_U32_ZERO, (size_t)tree->widget_count * sizeof(bool));
    }
    tree->retained_widget_count = tree->widget_count;
    tree->widget_count = UI_U32_ZERO;
    tree->last_frame_reshape_count = UI_U32_ZERO;
}

uint32_t ui_widget_tree_get_last_reshape_count(const UiWidgetTree *tree) { return tree != NULL ? tree->last_frame_reshape_count : UI_U32_ZERO; }

void ui_widget_tree_set_font_cache(UiWidgetTree *tree, const struct UiFontCache *cache) { ui_widget_tree_set_font_caches(tree, cache, NULL); }

void ui_widget_tree_set_font_caches(
    UiWidgetTree *tree, const struct UiFontCache *primary, const struct UiFontCache *secondary)
{
    if (tree != NULL) {
        tree->font_cache_primary = primary;
        tree->font_cache_secondary = secondary;
    }
}

static EngineResult ui_widget_tree_alloc_slot(
    UiWidgetTree *tree, uint32_t parent_idx, const UiTransform *transform, UiWidgetType type, uint32_t *out_idx)
{
    if (tree->widget_count >= UI_MAX_WIDGETS) return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    uint32_t idx = tree->widget_count++;
    UiWidget *w = &tree->widgets[idx];
    memset(w, (int)UI_U32_ZERO, sizeof(UiWidget));
    w->index = idx;
    w->parent_index = parent_idx;
    w->type = type;
    w->transform = *transform;
    w->requested_wrap_width = transform->rect.width;
    w->requested_rect_height = transform->rect.height;
    w->visible = true;
    w->active = true;
    w->dirty = true;
    w->dirty_flags = UI_DIRTY_CONTENT;
    w->texture = RHI_TEXTURE_HANDLE_INVALID;
    w->text_scale = UI_FLOAT_ONE;
    if (parent_idx != UI_WIDGET_INVALID_INDEX && parent_idx < tree->widget_count - UI_U32_ONE) {
        UiWidget *p = &tree->widgets[parent_idx];
        if (p->child_count < UI_MAX_CHILDREN) p->children[p->child_count++] = idx;
    }
    *out_idx = idx;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_create_panel(
    UiWidgetTree *tree, uint32_t parent_idx, const UiTransform *transform, Vec4 bg_color, uint32_t *out_idx)
{
    if (tree == NULL || transform == NULL || out_idx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = ui_widget_tree_alloc_slot(tree, parent_idx, transform, UI_WIDGET_TYPE_PANEL, out_idx);
    if (engine_result_is_error(res)) return res;
    tree->widgets[*out_idx].color = bg_color;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_create_nine_slice(
    UiWidgetTree *tree, uint32_t parent_idx, const UiTransform *transform,
    RhiTextureHandle texture, UiNineSlice slice, Vec4 color, uint32_t *out_idx)
{
    if (tree == NULL || transform == NULL || out_idx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = ui_widget_tree_alloc_slot(tree, parent_idx, transform, UI_WIDGET_TYPE_PANEL, out_idx);
    if (engine_result_is_error(res)) return res;
    UiWidget *w = &tree->widgets[*out_idx];
    w->texture = texture;
    w->nine_slice = slice;
    w->is_nine_slice = true;
    w->has_texture = true;
    w->color = color;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_create_text(
    UiWidgetTree *tree, uint32_t parent_idx, const UiTransform *transform,
    StringId key_id, const AssetFontAtlas *font, Vec4 color, UiTextAlign align, uint32_t *out_idx)
{
    if (tree == NULL || transform == NULL || out_idx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = ui_widget_tree_alloc_slot(tree, parent_idx, transform, UI_WIDGET_TYPE_TEXT, out_idx);
    if (engine_result_is_error(res)) return res;
    UiWidget *w = &tree->widgets[*out_idx];
    w->locale_key_id = key_id;
    w->font = font;
    w->color = color;
    w->align = align;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_create_text_direct(
    UiWidgetTree *tree, uint32_t parent_idx, const UiTransform *transform,
    StringView text, const AssetFontAtlas *font, RhiTextureHandle font_texture,
    Vec4 color, UiTextAlign align, uint32_t *out_idx)
{
    if (tree == NULL || transform == NULL || font == NULL || out_idx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    EngineResult res = ui_widget_tree_alloc_slot(tree, parent_idx, transform, UI_WIDGET_TYPE_TEXT, out_idx);
    if (engine_result_is_error(res)) return res;
    UiWidget *w = &tree->widgets[*out_idx];
    w->locale_key_id = STRING_ID_INVALID;
    w->font = font;
    w->texture = font_texture;
    w->color = color;
    w->align = align;
    w->has_direct_text = true;
    size_t copy_len = text.length_bytes < (UI_MAX_DIRECT_TEXT_LEN - UI_U32_ONE) ? text.length_bytes : (UI_MAX_DIRECT_TEXT_LEN - UI_U32_ONE);
    if (text.bytes != NULL && copy_len > UI_U32_ZERO) memcpy(w->direct_text, text.bytes, copy_len);
    w->direct_text[copy_len] = UI_CHAR_NULL;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_set_text_params(
    UiWidgetTree *tree, uint32_t widget_idx, const I18nFormatParam *params, uint32_t count)
{
    if (tree == NULL || widget_idx >= tree->widget_count || count > UI_MAX_PARAM_COUNT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    UiWidget *w = &tree->widgets[widget_idx];
    if (w->type != UI_WIDGET_TYPE_TEXT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    w->param_count = count;
    for (uint32_t i = UI_U32_ZERO; i < count; ++i) w->params[i] = params[i];
    w->dirty = true;
    w->dirty_flags |= UI_DIRTY_BINDING;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_set_text_scale(
    UiWidgetTree *tree, uint32_t widget_idx, float scale)
{
    if (tree == NULL || widget_idx >= tree->widget_count || scale <= UI_FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    UiWidget *w = &tree->widgets[widget_idx];
    if (w->type != UI_WIDGET_TYPE_TEXT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (w->text_scale != scale) {
        w->text_scale = scale;
        w->dirty = true;
        w->dirty_flags |= UI_DIRTY_SCALE;
    }
    return ENGINE_RESULT_OK;
}

static EngineResult ui_widget_tree_layout_recursive(UiWidgetTree *tree, uint32_t idx, UiRect parent_rect)
{
    UiWidget *w = &tree->widgets[idx];
    if (!w->visible) return ENGINE_RESULT_OK;
    if (w->type == UI_WIDGET_TYPE_TEXT) {
        EngineResult reshape_res = ui_widget_text_layout_retain_or_reshape(tree, w);
        if (engine_result_is_error(reshape_res)) return reshape_res;
    }
    EngineResult layout_res = ui_layout_compute_rect(&w->transform, parent_rect, &w->computed_rect);
    if (engine_result_is_error(layout_res)) return layout_res;
    if (w->child_count == UI_U32_ZERO) return ENGINE_RESULT_OK;

    if (w->transform.layout_dir != UI_LAYOUT_DIR_NONE) {
        UiRect child_rects[UI_MAX_CHILDREN];
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            uint32_t ci = w->children[c];
            layout_res = ui_layout_compute_rect(&tree->widgets[ci].transform, w->computed_rect, &child_rects[c]);
            if (engine_result_is_error(layout_res)) return layout_res;
        }
        layout_res = ui_layout_arrange_children(
            w->transform.layout_dir, w->computed_rect, w->transform.spacing, w->transform.padding, child_rects, w->child_count);
        if (engine_result_is_error(layout_res)) return layout_res;
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            uint32_t ci = w->children[c];
            tree->widgets[ci].computed_rect = child_rects[c];
            layout_res = ui_widget_tree_layout_recursive(tree, ci, child_rects[c]);
            if (engine_result_is_error(layout_res)) return layout_res;
        }
    } else {
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            layout_res = ui_widget_tree_layout_recursive(tree, w->children[c], w->computed_rect);
            if (engine_result_is_error(layout_res)) return layout_res;
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_update_layout(UiWidgetTree *tree, float canvas_w, float canvas_h)
{
    if (tree == NULL || canvas_w <= UI_FLOAT_ZERO || canvas_h <= UI_FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    uint32_t cur_gen = tree->i18n != NULL ? i18n_locale_generation(tree->i18n) : tree->last_locale_gen;
    bool locale_changed = (cur_gen != tree->last_locale_gen);
    tree->last_locale_gen = cur_gen;
    ui_widget_text_layout_reconcile_retained(tree, locale_changed);
    UiTextQuad *prev_quads_buf = tree->text_quads;
    uint32_t prev_quads_cnt = tree->text_quads_count;
    UiShapedText prev_shaped[UI_MAX_WIDGETS] = {0};
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) prev_shaped[i] = tree->widgets[i].shaped;
    if (tree->retained_quads != NULL) {
        tree->text_quads = tree->retained_quads;
        tree->retained_quads = prev_quads_buf;
    }
    tree->text_quads_count = UI_U32_ZERO;
    tree->last_frame_reshape_count = UI_U32_ZERO;
    UiRect root_rect = { UI_FLOAT_ZERO, UI_FLOAT_ZERO, canvas_w, canvas_h };
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        if (tree->widgets[i].parent_index == UI_WIDGET_INVALID_INDEX) {
            EngineResult layout_res = ui_widget_tree_layout_recursive(tree, i, root_rect);
            if (engine_result_is_error(layout_res)) {
                if (tree->retained_quads != NULL) {
                    tree->retained_quads = tree->text_quads;
                    tree->text_quads = prev_quads_buf;
                }
                tree->text_quads_count = prev_quads_cnt;
                for (uint32_t j = UI_U32_ZERO; j < tree->widget_count; ++j) tree->widgets[j].shaped = prev_shaped[j];
                return layout_res;
            }
        }
    }
    tree->retained_widget_count = UI_U32_ZERO;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_find_at_point(const UiWidgetTree *tree, Vec2 pt, uint32_t *out_idx)
{
    if (tree == NULL || out_idx == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    for (uint32_t i = tree->widget_count; i > UI_U32_ZERO; --i) {
        uint32_t curr = i - UI_U32_ONE;
        const UiWidget *w = &tree->widgets[curr];
        if (w->active && w->visible && ui_layout_rect_contains_point(w->computed_rect, pt)) {
            *out_idx = curr;
            return ENGINE_RESULT_OK;
        }
    }
    return ENGINE_RESULT_ERR_NOT_FOUND;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_get(const UiWidgetTree *tree, uint32_t idx, const UiWidget **out_widget)
{
    if (tree == NULL || idx >= tree->widget_count || out_widget == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    *out_widget = &tree->widgets[idx];
    return ENGINE_RESULT_OK;
}
