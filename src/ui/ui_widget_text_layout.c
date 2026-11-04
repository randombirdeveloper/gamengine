#include "ui/ui_widget_text_layout.h"
#include <string.h>
#include "memory/linear_arena.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_widget_tree.h"

static const UiFontCache *cache_for_font(const UiWidgetTree *tree, const AssetFontAtlas *font)
{
    if (tree->font_cache_primary != NULL && tree->font_cache_primary->font == font) return tree->font_cache_primary;
    if (tree->font_cache_secondary != NULL && tree->font_cache_secondary->font == font) return tree->font_cache_secondary;
    return NULL;
}

static bool params_differ(const UiWidget *a, const UiWidget *b)
{
    if (a->param_count != b->param_count) return true;
    for (uint32_t i = UI_U32_ZERO; i < a->param_count; ++i) {
        if (!string_view_equals(a->params[i].name, b->params[i].name) ||
            !string_view_equals(a->params[i].value, b->params[i].value)) {
            return true;
        }
    }
    return false;
}

static bool text_content_matches(const UiWidget *a, const UiWidget *b)
{
    if (a->has_direct_text != b->has_direct_text) return false;
    if (a->has_direct_text) {
        return strcmp(a->direct_text, b->direct_text) == (int)UI_U32_ZERO;
    }
    return a->locale_key_id == b->locale_key_id && !params_differ(a, b);
}

static uint32_t find_matching_retained(const UiWidgetTree *tree, const UiWidget *w, uint32_t idx)
{
    if (idx < tree->retained_widget_count && !tree->retained_claimed[idx] &&
        tree->retained_widgets[idx].type == UI_WIDGET_TYPE_TEXT &&
        tree->retained_widgets[idx].is_shadow == w->is_shadow &&
        text_content_matches(w, &tree->retained_widgets[idx])) {
        return idx;
    }
    for (uint32_t j = UI_U32_ZERO; j < tree->retained_widget_count; ++j) {
        const UiWidget *rw = &tree->retained_widgets[j];
        if (!tree->retained_claimed[j] && rw->type == UI_WIDGET_TYPE_TEXT &&
            rw->is_shadow == w->is_shadow && text_content_matches(w, rw) &&
            rw->font == w->font && rw->text_scale == w->text_scale &&
            rw->requested_wrap_width == w->requested_wrap_width && rw->align == w->align) {
            return j;
        }
    }
    if (idx < tree->retained_widget_count && !tree->retained_claimed[idx] &&
        tree->retained_widgets[idx].type == UI_WIDGET_TYPE_TEXT &&
        tree->retained_widgets[idx].is_shadow == w->is_shadow) {
        return idx;
    }
    return UI_WIDGET_INVALID_INDEX;
}

void ui_widget_text_layout_reconcile_retained(UiWidgetTree *tree, bool locale_changed)
{
    if (tree == NULL) return;
    if (tree->retained_widget_count == UI_U32_ZERO) {
        for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
            UiWidget *w = &tree->widgets[i];
            if (w->type != UI_WIDGET_TYPE_TEXT) continue;
            if (locale_changed) {
                w->dirty = true;
                w->dirty_flags |= UI_DIRTY_LOCALE;
            }
            const UiFontCache *cache = cache_for_font(tree, w->font);
            if (cache != NULL && cache->is_valid && w->shaped_font_gen != UI_U32_ZERO &&
                w->shaped_font_gen != cache->font_generation) {
                w->dirty = true;
                w->dirty_flags |= UI_DIRTY_FONT;
            }
        }
        return;
    }
    for (uint32_t i = UI_U32_ZERO; i < tree->widget_count; ++i) {
        UiWidget *w = &tree->widgets[i];
        if (w->type != UI_WIDGET_TYPE_TEXT) continue;
        uint32_t match_idx = find_matching_retained(tree, w, i);
        if (match_idx == UI_WIDGET_INVALID_INDEX) {
            w->dirty = true;
            if (w->dirty_flags == UI_DIRTY_NONE) w->dirty_flags = UI_DIRTY_CONTENT;
            continue;
        }
        tree->retained_claimed[match_idx] = true;
        const UiWidget *rw = &tree->retained_widgets[match_idx];
        uint32_t diff = rw->dirty ? (rw->dirty_flags != UI_DIRTY_NONE ? rw->dirty_flags : UI_DIRTY_CONTENT) : UI_DIRTY_NONE;
        if (locale_changed) diff |= UI_DIRTY_LOCALE;
        if (w->has_direct_text != rw->has_direct_text) {
            diff |= UI_DIRTY_CONTENT;
        } else if (w->has_direct_text) {
            if (strcmp(w->direct_text, rw->direct_text) != (int)UI_U32_ZERO) {
                diff |= w->is_binding_text ? (UI_DIRTY_BINDING | UI_DIRTY_CONTENT) : UI_DIRTY_CONTENT;
            }
        } else {
            if (w->locale_key_id != rw->locale_key_id) diff |= UI_DIRTY_CONTENT;
            if (params_differ(w, rw)) diff |= UI_DIRTY_BINDING;
        }
        if (w->align != rw->align || w->requested_wrap_width != rw->requested_wrap_width) diff |= UI_DIRTY_LAYOUT;
        const UiFontCache *cache = cache_for_font(tree, w->font);
        uint32_t cur_fgen = (cache != NULL && cache->is_valid) ? cache->font_generation : UI_U32_ONE;
        if (w->font != rw->font || w->texture.slot_index != rw->texture.slot_index ||
            w->texture.generation != rw->texture.generation ||
            (rw->shaped_font_gen != UI_U32_ZERO && rw->shaped_font_gen != cur_fgen)) {
            diff |= UI_DIRTY_FONT;
        }
        if (w->text_scale != rw->text_scale) diff |= UI_DIRTY_SCALE;
        w->shaped = rw->shaped;
        w->shaped_font_gen = rw->shaped_font_gen;
        w->dirty_flags = diff;
        w->dirty = (diff != UI_DIRTY_NONE);
    }
}

static EngineResult resolve_text(
    UiWidgetTree *tree, UiWidget *widget, LinearArena *scratch_arena,
    StringView *out_text, char **out_formatted, size_t *out_length)
{
    if (widget->has_direct_text) {
        *out_text = string_view_from_cstr(widget->direct_text);
        return ENGINE_RESULT_OK;
    }
    if (tree->i18n == NULL || widget->locale_key_id == STRING_ID_INVALID) return ENGINE_RESULT_OK;
    if (widget->param_count == UI_U32_ZERO) return i18n_get_text(tree->i18n, widget->locale_key_id, out_text);
    Allocator *scratch_allocator = linear_arena_as_allocator(scratch_arena);
    EngineResult result = i18n_format_text(
        tree->i18n, scratch_allocator, widget->locale_key_id, widget->params,
        widget->param_count, out_formatted, out_length);
    if (engine_result_is_ok(result) && *out_formatted != NULL) {
        *out_text = string_view_from_parts(*out_formatted, *out_length);
    }
    return result;
}

EngineResult ui_widget_text_layout_reshape(UiWidgetTree *tree, UiWidget *widget)
{
    if (tree == NULL || widget == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (widget->type != UI_WIDGET_TYPE_TEXT || widget->font == NULL) return ENGINE_RESULT_OK;
    StringView text = {0};
    char *formatted = NULL;
    size_t formatted_length = UI_U32_ZERO;
    uint8_t scratch_buffer[UI_MAX_FORMATTED_BYTES];
    LinearArena scratch_arena = {0};
    EngineResult result = linear_arena_init_from_buffer(
        scratch_buffer, sizeof(scratch_buffer), &scratch_arena);
    if (engine_result_is_error(result)) return result;
    result = resolve_text(
        tree, widget, &scratch_arena, &text, &formatted, &formatted_length);
    if (engine_result_is_error(result)) return result;
    uint32_t capacity = tree->text_quads_count < tree->text_quads_capacity
        ? tree->text_quads_capacity - tree->text_quads_count : UI_U32_ZERO;
    UiTextQuad *destination = capacity > UI_U32_ZERO
        ? &tree->text_quads[tree->text_quads_count] : NULL;
    float scale = widget->text_scale > UI_FLOAT_ZERO ? widget->text_scale : UI_FLOAT_ONE;
    float max_width = widget->transform.rect.width > UI_FLOAT_ZERO
        ? (widget->transform.rect.width / scale) : UI_FLOAT_ZERO;
    const UiFontCache *cache = cache_for_font(tree, widget->font);
    UiShapedText new_shaped = {0};
    result = ui_text_shaper_shape_cached(
        widget->font, cache, text, max_width,
        widget->align, widget->color, destination, capacity, &new_shaped);
    if (engine_result_is_error(result)) return result;
    if (widget->shaped.is_owned) {
        EngineResult free_result = ui_text_shaper_free(tree->allocator, &widget->shaped);
        if (engine_result_is_error(free_result)) return free_result;
    }
    widget->shaped = new_shaped;
    widget->shaped_font_gen = (cache != NULL && cache->is_valid) ? cache->font_generation : UI_U32_ONE;
    tree->text_quads_count += widget->shaped.quad_count;
    tree->last_frame_reshape_count += UI_U32_ONE;
    tree->total_reshape_count += UI_U32_ONE;
    if (widget->transform.rect.width <= UI_FLOAT_ZERO) widget->transform.rect.width = widget->shaped.bounds_width * scale;
    if (widget->transform.rect.height <= UI_FLOAT_ZERO) widget->transform.rect.height = widget->shaped.bounds_height * scale;
    widget->dirty = false;
    widget->dirty_flags = UI_DIRTY_NONE;
    return ENGINE_RESULT_OK;
}

EngineResult ui_widget_text_layout_retain_or_reshape(UiWidgetTree *tree, UiWidget *widget)
{
    if (tree == NULL || widget == NULL) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (widget->type != UI_WIDGET_TYPE_TEXT || widget->font == NULL) return ENGINE_RESULT_OK;
    if (widget->dirty) return ui_widget_text_layout_reshape(tree, widget);
    if (tree->text_quads_count + widget->shaped.quad_count > tree->text_quads_capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    if (widget->shaped.quad_count > UI_U32_ZERO && widget->shaped.quads != NULL && tree->text_quads != NULL) {
        UiTextQuad *dest = &tree->text_quads[tree->text_quads_count];
        if (dest != widget->shaped.quads) {
            memcpy(dest, widget->shaped.quads, (size_t)widget->shaped.quad_count * sizeof(UiTextQuad));
        }
        widget->shaped.quads = dest;
        tree->text_quads_count += widget->shaped.quad_count;
    }
    float scale = widget->text_scale > UI_FLOAT_ZERO ? widget->text_scale : UI_FLOAT_ONE;
    if (widget->transform.rect.width <= UI_FLOAT_ZERO) widget->transform.rect.width = widget->shaped.bounds_width * scale;
    if (widget->transform.rect.height <= UI_FLOAT_ZERO) widget->transform.rect.height = widget->shaped.bounds_height * scale;
    return ENGINE_RESULT_OK;
}
