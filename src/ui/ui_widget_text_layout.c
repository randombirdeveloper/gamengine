#include "ui/ui_widget_text_layout.h"
#include "memory/linear_arena.h"
#include "ui/ui_font_cache.h"
#include "ui/ui_widget_tree.h"

static const UiFontCache *cache_for_font(const UiWidgetTree *tree, const AssetFontAtlas *font)
{
    if (tree->font_cache_primary != NULL && tree->font_cache_primary->font == font) return tree->font_cache_primary;
    if (tree->font_cache_secondary != NULL && tree->font_cache_secondary->font == font) return tree->font_cache_secondary;
    return NULL;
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
    if (widget->shaped.is_owned) {
        EngineResult free_result = ui_text_shaper_free(tree->allocator, &widget->shaped);
        if (engine_result_is_error(free_result)) return free_result;
    }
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
    result = ui_text_shaper_shape_cached(
        widget->font, cache_for_font(tree, widget->font), text, max_width,
        widget->align, widget->color, destination, capacity, &widget->shaped);
    if (engine_result_is_error(result)) return result;
    tree->text_quads_count += widget->shaped.quad_count;
    if (widget->transform.rect.width <= UI_FLOAT_ZERO) widget->transform.rect.width = widget->shaped.bounds_width * scale;
    if (widget->transform.rect.height <= UI_FLOAT_ZERO) widget->transform.rect.height = widget->shaped.bounds_height * scale;
    widget->dirty = false;
    return ENGINE_RESULT_OK;
}
