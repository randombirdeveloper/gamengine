#include "ui/ui_widget_tree.h"
#include <string.h>
#include "memory/linear_arena.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_layout.h"

ENGINE_NODISCARD EngineResult ui_widget_tree_init(
    UiWidgetTree *tree, Allocator *allocator, I18nContext *i18n)
{
    if (tree == NULL || allocator == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    memset(tree, (int)UI_U32_ZERO, sizeof(UiWidgetTree));
    tree->allocator = allocator;
    tree->i18n = i18n;
    tree->last_locale_gen = i18n != NULL ? i18n_locale_generation(i18n) : UI_U32_ZERO;
    tree->text_quads_capacity = UI_MAX_TEXT_QUADS;
    size_t qbytes = (size_t)UI_MAX_TEXT_QUADS * sizeof(UiTextQuad);
    EngineResult qres = allocator_alloc(allocator, qbytes, UI_ALIGN_VERTEX, (void **)&tree->text_quads);
    if (engine_result_is_error(qres)) {
        tree->text_quads = NULL;
        tree->text_quads_capacity = UI_U32_ZERO;
        return qres;
    }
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
    if (tree->text_quads != NULL && tree->text_quads_capacity > UI_U32_ZERO) {
        size_t qbytes = (size_t)tree->text_quads_capacity * sizeof(UiTextQuad);
        engine_result_ignore(allocator_free(tree->allocator, tree->text_quads, qbytes));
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
    tree->text_quads_count = UI_U32_ZERO;
}

void ui_widget_tree_set_font_cache(UiWidgetTree *tree, const struct UiFontCache *cache)
{
    if (tree != NULL) tree->font_cache = cache;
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
    w->visible = true;
    w->active = true;
    w->dirty = true;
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
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult ui_widget_tree_set_text_scale(
    UiWidgetTree *tree, uint32_t widget_idx, float scale)
{
    if (tree == NULL || widget_idx >= tree->widget_count || scale <= UI_FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    UiWidget *w = &tree->widgets[widget_idx];
    if (w->type != UI_WIDGET_TYPE_TEXT) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    w->text_scale = scale;
    w->dirty = true;
    return ENGINE_RESULT_OK;
}

static void ui_widget_tree_reshape_text(UiWidgetTree *tree, UiWidget *w)
{
    if (w->type != UI_WIDGET_TYPE_TEXT || w->font == NULL) return;
    if (w->shaped.is_owned) {
        engine_result_ignore(ui_text_shaper_free(tree->allocator, &w->shaped));
    }
    StringView text_sv = {0};
    char *fmt_str = NULL;
    size_t fmt_len = UI_U32_ZERO;
    uint8_t scratch_buf[UI_MAX_FORMATTED_BYTES];
    LinearArena scratch_arena = {0};

    if (w->has_direct_text) {
        text_sv = string_view_from_cstr(w->direct_text);
    } else if (tree->i18n != NULL && w->locale_key_id != STRING_ID_INVALID) {
        if (w->param_count > UI_U32_ZERO) {
            if (linear_arena_init_from_buffer(scratch_buf, sizeof(scratch_buf), &scratch_arena) == ENGINE_RESULT_OK) {
                Allocator *salloc = linear_arena_as_allocator(&scratch_arena);
                EngineResult fres = i18n_format_text(tree->i18n, salloc, w->locale_key_id, w->params, w->param_count, &fmt_str, &fmt_len);
                if (engine_result_is_ok(fres) && fmt_str != NULL) text_sv = string_view_from_parts(fmt_str, fmt_len);
            }
        } else {
            engine_result_ignore(i18n_get_text(tree->i18n, w->locale_key_id, &text_sv));
        }
    }

    uint32_t quad_cap = (tree->text_quads != NULL && tree->text_quads_count < tree->text_quads_capacity)
        ? (tree->text_quads_capacity - tree->text_quads_count) : UI_U32_ZERO;
    UiTextQuad *quad_dest = (tree->text_quads != NULL) ? &tree->text_quads[tree->text_quads_count] : NULL;

    EngineResult sres = ui_text_shaper_shape_cached(
        w->font, tree->font_cache, text_sv, w->transform.rect.width, w->align, w->color, quad_dest, quad_cap, &w->shaped);
    if (engine_result_is_ok(sres)) {
        tree->text_quads_count += w->shaped.quad_count;
    }
    float sc = (w->text_scale > UI_FLOAT_ZERO) ? w->text_scale : UI_FLOAT_ONE;
    if (w->transform.rect.width <= UI_FLOAT_ZERO) w->transform.rect.width = w->shaped.bounds_width * sc;
    if (w->transform.rect.height <= UI_FLOAT_ZERO) w->transform.rect.height = w->shaped.bounds_height * sc;
    w->dirty = false;
}

static void ui_widget_tree_layout_recursive(UiWidgetTree *tree, uint32_t idx, UiRect parent_rect)
{
    UiWidget *w = &tree->widgets[idx];
    if (!w->visible) return;
    if (w->dirty && w->type == UI_WIDGET_TYPE_TEXT) ui_widget_tree_reshape_text(tree, w);
    engine_result_ignore(ui_layout_compute_rect(&w->transform, parent_rect, &w->computed_rect));
    if (w->child_count == UI_U32_ZERO) return;

    if (w->transform.layout_dir != UI_LAYOUT_DIR_NONE) {
        UiRect child_rects[UI_MAX_CHILDREN];
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            uint32_t ci = w->children[c];
            engine_result_ignore(ui_layout_compute_rect(&tree->widgets[ci].transform, w->computed_rect, &child_rects[c]));
        }
        engine_result_ignore(ui_layout_arrange_children(w->transform.layout_dir, w->computed_rect,
                                                       w->transform.spacing, w->transform.padding,
                                                       child_rects, w->child_count));
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            uint32_t ci = w->children[c];
            tree->widgets[ci].computed_rect = child_rects[c];
            ui_widget_tree_layout_recursive(tree, ci, child_rects[c]);
        }
    } else {
        for (uint32_t c = UI_U32_ZERO; c < w->child_count; ++c) {
            ui_widget_tree_layout_recursive(tree, w->children[c], w->computed_rect);
        }
    }
}

ENGINE_NODISCARD EngineResult ui_widget_tree_update_layout(UiWidgetTree *tree, float canvas_w, float canvas_h)
{
    if (tree == NULL || canvas_w <= UI_FLOAT_ZERO || canvas_h <= UI_FLOAT_ZERO) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (tree->i18n != NULL) {
        uint32_t cur_gen = i18n_locale_generation(tree->i18n);
        if (cur_gen != tree->last_locale_gen) {
            tree->last_locale_gen = cur_gen;
            for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
                if (tree->widgets[i].type == UI_WIDGET_TYPE_TEXT) tree->widgets[i].dirty = true;
            }
        }
    }
    UiRect root_rect = { UI_FLOAT_ZERO, UI_FLOAT_ZERO, canvas_w, canvas_h };
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        if (tree->widgets[i].parent_index == UI_WIDGET_INVALID_INDEX) {
            ui_widget_tree_layout_recursive(tree, i, root_rect);
        }
    }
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
