#include "game/fps_ui_ink_bounds.h"
#include "core/core_defs.h"
#include "game/fps_hud_layout.h"
#include "game/fps_ui_hud_widgets_defs.h"
#include "game/fps_ui_renderer.h"

static bool compute_widget_ink_rect(const UiWidget *w, UiRect *out_ink)
{
    if (w == NULL || !w->visible || w->is_shadow || w->type != UI_WIDGET_TYPE_TEXT || w->shaped.quad_count == FPS_UI_U32_ZERO || w->shaped.quads == NULL) return false;
    float sc = w->text_scale > FPS_UI_F32_ZERO ? w->text_scale : FPS_UI_F32_ONE;
    float min_x = FPS_UI_F32_LARGE, min_y = FPS_UI_F32_LARGE, max_x = -FPS_UI_F32_LARGE, max_y = -FPS_UI_F32_LARGE;
    for (uint32_t q = FPS_UI_U32_ZERO; q < w->shaped.quad_count; ++q) {
        for (uint32_t v = FPS_UI_U32_ZERO; v < UI_VERTICES_PER_QUAD; ++v) {
            float vx = w->computed_rect.x + (w->shaped.quads[q].vertices[v].position.x * sc);
            float vy = w->computed_rect.y + (w->shaped.quads[q].vertices[v].position.y * sc);
            if (vx < min_x) min_x = vx;
            if (vy < min_y) min_y = vy;
            if (vx > max_x) max_x = vx;
            if (vy > max_y) max_y = vy;
        }
    }
    *out_ink = (UiRect){ min_x, min_y, max_x - min_x, max_y - min_y };
    return (max_x > min_x && max_y > min_y);
}

static bool ink_rects_overlap(const UiRect *a, const UiRect *b)
{
    if (a->x + a->width <= b->x + FPS_UI_INK_EPSILON || b->x + b->width <= a->x + FPS_UI_INK_EPSILON) return false;
    if (a->y + a->height <= b->y + FPS_UI_INK_EPSILON || b->y + b->height <= a->y + FPS_UI_INK_EPSILON) return false;
    return true;
}

EngineResult fps_ui_ink_bounds_validate(const FpsUiRenderer *r)
{
    if (r == NULL || !r->is_initialized) return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    if (engine_result_is_error(fps_hud_layout_validate_no_overlap(&r->layout, r->canvas_width, r->canvas_height))) return ENGINE_RESULT_ERR_CORRUPT_STATE;
    for (uint32_t i = FPS_UI_U32_ZERO; i < r->tree.widget_count; ++i) {
        const UiWidget *wi = &r->tree.widgets[i];
        UiRect ink_i = {0};
        if (!compute_widget_ink_rect(wi, &ink_i)) continue;
        if (ink_i.x < -FPS_UI_INK_EPSILON || ink_i.y < -FPS_UI_INK_EPSILON || ink_i.x + ink_i.width > r->canvas_width + FPS_UI_INK_EPSILON || ink_i.y + ink_i.height > r->canvas_height + FPS_UI_INK_EPSILON) {
            return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
        if (wi->computed_rect.width > FPS_UI_F32_ZERO && wi->computed_rect.height > FPS_UI_F32_ZERO) {
            if (ink_i.x < wi->computed_rect.x - FPS_UI_INK_EPSILON || ink_i.y < wi->computed_rect.y - FPS_UI_INK_EPSILON ||
                ink_i.x + ink_i.width > wi->computed_rect.x + wi->computed_rect.width + FPS_UI_INK_EPSILON ||
                ink_i.y + ink_i.height > wi->computed_rect.y + wi->computed_rect.height + FPS_UI_INK_EPSILON) {
                return ENGINE_RESULT_ERR_CORRUPT_STATE;
            }
        }
        bool i_is_menu = (i >= r->menu_widget_start_index);
        for (uint32_t j = i + FPS_UI_U32_ONE; j < r->tree.widget_count; ++j) {
            if ((j >= r->menu_widget_start_index) != i_is_menu) continue;
            UiRect ink_j = {0};
            if (!compute_widget_ink_rect(&r->tree.widgets[j], &ink_j)) continue;
            if (ink_rects_overlap(&ink_i, &ink_j)) return ENGINE_RESULT_ERR_CORRUPT_STATE;
        }
    }
    if (r->menu.active_screen != FPS_MENU_SCREEN_NONE) {
        for (uint32_t a = FPS_UI_U32_ZERO; a < r->menu.item_count; ++a) {
            for (uint32_t b = a + FPS_UI_U32_ONE; b < r->menu.item_count; ++b) {
                if (ink_rects_overlap(&r->menu.items[a].rect, &r->menu.items[b].rect)) return ENGINE_RESULT_ERR_CORRUPT_STATE;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_renderer_validate_ink_bounds(const FpsUiRenderer *r)
{
    return fps_ui_ink_bounds_validate(r);
}
