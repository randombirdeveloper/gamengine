#include "editor/editor_view.h"
#include <stddef.h>
#include <string.h>
#include "editor/editor_defs.h"
#include "editor/editor_font.h"
#include "editor/editor_panels_draw.h"
#include "memory/memory_defs.h"

struct EditorView {
    Allocator *allocator;
    EditorDockspace dockspace;
    uint32_t width;
    uint32_t height;
};

static void view_fill_rect(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t color)
{
    int32_t x0 = (rx < EDITOR_VIEW_ZERO) ? EDITOR_VIEW_ZERO : rx;
    int32_t y0 = (ry < EDITOR_VIEW_ZERO) ? EDITOR_VIEW_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)fb_w) ? (int32_t)fb_w : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)fb_h) ? (int32_t)fb_h : (ry + rh);
    for (int32_t py = y0; py < y1; py += EDITOR_VIEW_ONE) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += EDITOR_VIEW_ONE) {
            pixels[row + (size_t)px] = color;
        }
    }
}

static void view_draw_toolbar(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const EditorContext *ctx)
{
    view_fill_rect(pixels, fb_w, fb_h, EDITOR_VIEW_ZERO, EDITOR_VIEW_ZERO, (int32_t)fb_w, EDITOR_VIEW_ROW_HEIGHT, EDITOR_COLOR_MENU_BG);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_MENU_BAR, EDITOR_VIEW_TB_PAD_X, EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_TEXT, EDITOR_VIEW_ONE);

    int32_t sub_w = editor_font_string_width(EDITOR_STR_SUBTITLE, EDITOR_VIEW_ONE);
    if ((int32_t)fb_w > sub_w + EDITOR_VIEW_SUBTITLE_PAD_X) {
        editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_SUBTITLE, (int32_t)fb_w - sub_w - EDITOR_VIEW_TB_PAD_X, EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_TEXT_DIM, EDITOR_VIEW_ONE);
    }

    view_fill_rect(pixels, fb_w, fb_h, EDITOR_VIEW_ZERO, EDITOR_VIEW_ROW_HEIGHT, (int32_t)fb_w, EDITOR_VIEW_ROW_HEIGHT, EDITOR_COLOR_TOOLBAR);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_TOOLS, EDITOR_VIEW_TB_PAD_X, EDITOR_VIEW_ROW_HEIGHT + EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);

    int32_t play_x = ((int32_t)fb_w / EDITOR_VIEW_TWO) - EDITOR_VIEW_PLAY_OFFSET_X;
    bool is_play = (ctx != NULL && ctx->is_playing);
    uint32_t p_col = is_play ? EDITOR_COLOR_BTN_PAUSE : EDITOR_COLOR_BTN_PLAY;
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_PLAY, play_x, EDITOR_VIEW_ROW_HEIGHT + EDITOR_VIEW_TB_PAD_Y, p_col, EDITOR_VIEW_ONE);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_PAUSE, play_x + EDITOR_VIEW_PAUSE_OFFSET_X, EDITOR_VIEW_ROW_HEIGHT + EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_STEP, play_x + EDITOR_VIEW_STEP_OFFSET_X, EDITOR_VIEW_ROW_HEIGHT + EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);

    int32_t rb_w = editor_font_string_width(EDITOR_STR_RIGHT_BAR, EDITOR_VIEW_ONE);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_RIGHT_BAR, (int32_t)fb_w - rb_w - EDITOR_VIEW_TB_PAD_X, EDITOR_VIEW_ROW_HEIGHT + EDITOR_VIEW_TB_PAD_Y, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);
    view_fill_rect(pixels, fb_w, fb_h, EDITOR_VIEW_ZERO, EDITOR_VIEW_BAR_HEIGHT - EDITOR_VIEW_ONE, (int32_t)fb_w, EDITOR_VIEW_ONE, EDITOR_COLOR_BORDER);
}

static void view_draw_grid(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *vp)
{
    int32_t vx = (int32_t)vp->x;
    int32_t vy = (int32_t)vp->y;
    int32_t vw = (int32_t)vp->width;
    int32_t vh = (int32_t)vp->height;
    view_fill_rect(pixels, fb_w, fb_h, vx, vy, vw, vh, EDITOR_COLOR_VIEWPORT_BG);

    int32_t horizon = vy + (vh / EDITOR_VIEW_TWO);
    view_fill_rect(pixels, fb_w, fb_h, vx, horizon, vw, EDITOR_VIEW_ONE, EDITOR_COLOR_GRID_HORIZON);

    for (int32_t gy = horizon; gy < vy + vh; gy += EDITOR_VIEW_GRID_STEP) {
        view_fill_rect(pixels, fb_w, fb_h, vx, gy, vw, EDITOR_VIEW_ONE, EDITOR_COLOR_GRID);
    }
    for (int32_t gx = vx; gx < vx + vw; gx += EDITOR_VIEW_GRID_STEP) {
        view_fill_rect(pixels, fb_w, fb_h, gx, horizon, EDITOR_VIEW_ONE, vh / EDITOR_VIEW_TWO, EDITOR_COLOR_GRID);
    }
}

static void view_draw_cube_gizmo(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t cx,
    int32_t cy)
{
    view_fill_rect(pixels, fb_w, fb_h, cx, cy, EDITOR_VIEW_CUBE_SZ, EDITOR_VIEW_CUBE_SZ, EDITOR_COLOR_BORDER);
    view_fill_rect(pixels, fb_w, fb_h, cx + EDITOR_VIEW_GIZMO_Y_OFF_X, cy - EDITOR_VIEW_GIZMO_AXIS_LEN, EDITOR_VIEW_TWO, EDITOR_VIEW_GIZMO_AXIS_LEN, EDITOR_COLOR_GIZMO_Y);
    editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_Y, cx + EDITOR_VIEW_GIZMO_CHAR_Y_OFF_X, cy - EDITOR_VIEW_GIZMO_CHAR_Y_OFF_Y, EDITOR_COLOR_GIZMO_Y, EDITOR_VIEW_ONE);

    view_fill_rect(pixels, fb_w, fb_h, cx + EDITOR_VIEW_CUBE_SZ, cy + EDITOR_VIEW_GIZMO_Y_OFF_X, EDITOR_VIEW_GIZMO_AXIS_LEN, EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_X);
    editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_X, cx + EDITOR_VIEW_CUBE_SZ + EDITOR_VIEW_GIZMO_CHAR_X_OFF_X, cy + EDITOR_VIEW_GIZMO_CHAR_X_OFF_Y, EDITOR_COLOR_GIZMO_X, EDITOR_VIEW_ONE);

    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_GIZMO_Z_OFF_X, cy + EDITOR_VIEW_GIZMO_Z_OFF_Y, EDITOR_VIEW_GIZMO_Z_OFF_X, EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_Z);
    editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_Z, cx - EDITOR_VIEW_GIZMO_CHAR_Z_OFF_X, cy + EDITOR_VIEW_GIZMO_CHAR_Z_OFF_Y, EDITOR_COLOR_GIZMO_Z, EDITOR_VIEW_ONE);

    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_PERSP, cx - EDITOR_VIEW_PERSP_OFF_X, cy + EDITOR_VIEW_CUBE_SZ + EDITOR_VIEW_FOUR, EDITOR_COLOR_TEXT_DIM, EDITOR_VIEW_ONE);
}

static void view_draw_viewport(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *vp)
{
    view_draw_grid(pixels, fb_w, fb_h, vp);

    int32_t vx = (int32_t)vp->x;
    int32_t vy = (int32_t)vp->y;
    int32_t vw = (int32_t)vp->width;
    int32_t vh = (int32_t)vp->height;

    view_fill_rect(pixels, fb_w, fb_h, vx, vy, vw, EDITOR_VIEW_ROW_HEIGHT, EDITOR_COLOR_PANEL_HEADER);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_SCENE_TABS, vx + PANELS_DRAW_PAD_X, vy + PANELS_DRAW_PAD_Y, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);

    view_fill_rect(pixels, fb_w, fb_h, vx, vy + EDITOR_VIEW_ROW_HEIGHT, vw, EDITOR_VIEW_ROW_HEIGHT, EDITOR_COLOR_TOOLBAR);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_SCENE_SUBBAR, vx + PANELS_DRAW_PAD_X, vy + EDITOR_VIEW_ROW_HEIGHT + PANELS_DRAW_PAD_Y, EDITOR_COLOR_TEXT_DIM, EDITOR_VIEW_ONE);

    int32_t cx = vx + (vw / EDITOR_VIEW_TWO);
    int32_t cy = vy + (vh / EDITOR_VIEW_TWO) + EDITOR_VIEW_GROUND_OFFSET_Y;

    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_RING_RADIUS_X, cy + EDITOR_VIEW_RING_RADIUS_Y, EDITOR_VIEW_RING_DIAMETER_X, EDITOR_VIEW_TWO, EDITOR_COLOR_SELECTION_RING);
    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_RING_RADIUS_X, cy - EDITOR_VIEW_RING_RADIUS_Y, EDITOR_VIEW_RING_DIAMETER_X, EDITOR_VIEW_TWO, EDITOR_COLOR_SELECTION_RING);
    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_RING_RADIUS_X, cy - EDITOR_VIEW_RING_RADIUS_Y, EDITOR_VIEW_TWO, EDITOR_VIEW_RING_DIAMETER_Y, EDITOR_COLOR_SELECTION_RING);
    view_fill_rect(pixels, fb_w, fb_h, cx + EDITOR_VIEW_RING_RADIUS_X, cy - EDITOR_VIEW_RING_RADIUS_Y, EDITOR_VIEW_TWO, EDITOR_VIEW_RING_DIAMETER_Y, EDITOR_COLOR_SELECTION_RING);

    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_CHAR_HALF_W, cy - EDITOR_VIEW_CHAR_H, EDITOR_VIEW_CHAR_W, EDITOR_VIEW_CHAR_H, EDITOR_COLOR_PLAYER);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_PLAYER, cx - EDITOR_VIEW_CHAR_TEXT_OFF_X, cy + EDITOR_VIEW_CHAR_TEXT_OFF_Y, EDITOR_COLOR_PLAYER, EDITOR_VIEW_ONE);

    int32_t lt_x = vx + EDITOR_VIEW_LIGHT_X;
    int32_t lt_y = vy + EDITOR_VIEW_LIGHT_Y;
    view_fill_rect(pixels, fb_w, fb_h, lt_x, lt_y, EDITOR_VIEW_LIGHT_SZ, EDITOR_VIEW_LIGHT_SZ, EDITOR_COLOR_LIGHT);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_LIGHT, lt_x + EDITOR_VIEW_LIGHT_LABEL_OFF, lt_y, EDITOR_COLOR_LIGHT, EDITOR_VIEW_ONE);

    view_draw_cube_gizmo(pixels, fb_w, fb_h, vx + vw - EDITOR_VIEW_CUBE_OFF_X, vy + EDITOR_VIEW_CUBE_OFF_Y);
}

static UiRect view_get_panel_rect(const EditorDockspace *ds, uint32_t panel_id)
{
    const EditorDockPanel *panel = NULL;
    if (editor_dockspace_get_panel(ds, panel_id, &panel) == ENGINE_RESULT_OK && panel != NULL) {
        return panel->bounds;
    }
    UiRect zero = {EDITOR_F32_ZERO, EDITOR_F32_ZERO, EDITOR_F32_ZERO, EDITOR_F32_ZERO};
    return zero;
}

static EngineResult view_setup_dockspace(EditorView *v, uint32_t w, uint32_t h)
{
    UiRect bounds = {EDITOR_F32_ZERO, (float)EDITOR_VIEW_BAR_HEIGHT, (float)w, (float)(h - EDITOR_VIEW_BAR_HEIGHT)};
    EngineResult res = editor_dockspace_set_container_bounds(&v->dockspace, bounds);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    static const struct { uint32_t id; const char *name; EditorDockSlot slot; } PDESC[EDITOR_VIEW_PANEL_COUNT] = {
        { EDITOR_PANEL_ID_VIEWPORT, EDITOR_VIEW_NAME_VIEWPORT, EDITOR_DOCK_SLOT_CENTER },
        { EDITOR_PANEL_ID_HIERARCHY, EDITOR_VIEW_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT },
        { EDITOR_PANEL_ID_INSPECTOR, EDITOR_VIEW_NAME_INSPECTOR, EDITOR_DOCK_SLOT_RIGHT },
        { EDITOR_PANEL_ID_ASSETS, EDITOR_VIEW_NAME_ASSETS, EDITOR_DOCK_SLOT_BOTTOM },
        { EDITOR_PANEL_ID_CONSOLE, EDITOR_VIEW_NAME_CONSOLE, EDITOR_DOCK_SLOT_BOTTOM }
    };
    for (size_t i = EDITOR_VIEW_ZERO_SZ; i < EDITOR_VIEW_PANEL_COUNT; i += EDITOR_VIEW_ONE_SZ) {
        res = editor_dockspace_register_panel(&v->dockspace, PDESC[i].id, PDESC[i].name, PDESC[i].slot);
        if (res != ENGINE_RESULT_OK) {
            return res;
        }
    }
    res = editor_dockspace_set_split_ratios(&v->dockspace, EDITOR_VIEW_SPLIT_LEFT, EDITOR_VIEW_SPLIT_RIGHT, EDITOR_VIEW_SPLIT_BOTTOM);
    return res;
}

EngineResult editor_view_create(
    Allocator *allocator,
    uint32_t width,
    uint32_t height,
    EditorView **out_view)
{
    if (allocator == NULL || out_view == NULL || width < EDITOR_VIEW_MIN_WIDTH || height < EDITOR_VIEW_MIN_HEIGHT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_view = NULL;
    EditorView *v = NULL;
    EngineResult res = allocator_alloc_zeroed(allocator, sizeof(EditorView), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&v);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }
    v->allocator = allocator;
    v->width = width;
    v->height = height;
    res = editor_dockspace_init(&v->dockspace, allocator);
    if (res == ENGINE_RESULT_OK) {
        res = view_setup_dockspace(v, width, height);
    }
    if (res != ENGINE_RESULT_OK) {
        engine_result_ignore(allocator_free(allocator, v, sizeof(EditorView)));
        return res;
    }
    *out_view = v;
    return ENGINE_RESULT_OK;
}

EngineResult editor_view_destroy(EditorView *view)
{
    if (view == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    Allocator *alloc = view->allocator;
    engine_result_ignore(editor_dockspace_cleanup(&view->dockspace));
    return allocator_free(alloc, view, sizeof(EditorView));
}

EngineResult editor_view_resize(
    EditorView *view,
    uint32_t new_width,
    uint32_t new_height)
{
    if (view == NULL || new_width < EDITOR_VIEW_MIN_WIDTH || new_height < EDITOR_VIEW_MIN_HEIGHT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view->width = new_width;
    view->height = new_height;
    UiRect bounds = {EDITOR_F32_ZERO, (float)EDITOR_VIEW_BAR_HEIGHT, (float)new_width, (float)(new_height - EDITOR_VIEW_BAR_HEIGHT)};
    EngineResult res = editor_dockspace_set_container_bounds(&view->dockspace, bounds);
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_recalculate(&view->dockspace);
    }
    return res;
}

EngineResult editor_view_render(
    EditorView *view,
    const EditorContext *context,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height)
{
    if (view == NULL || pixels == NULL || width == EDITOR_U32_ZERO || height == EDITOR_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    view_fill_rect(pixels, width, height, EDITOR_VIEW_ZERO, EDITOR_VIEW_ZERO, (int32_t)width, (int32_t)height, EDITOR_COLOR_VIEW_BG);
    view_draw_toolbar(pixels, width, height, context);

    UiRect vp_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_VIEWPORT);
    UiRect hier_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_HIERARCHY);
    UiRect insp_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_INSPECTOR);
    UiRect bottom_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_ASSETS);

    uint32_t sel_idx = (context != NULL && context->has_selection) ? context->selected_entity.slot_index : PANELS_ASSET_SPECIAL_ID;
    uint32_t ent_cnt = (context != NULL && context->entity_count > EDITOR_U32_ZERO) ? context->entity_count : (uint32_t)PANELS_BASE_HIERARCHY_ITEMS;
    EditorMode mode = (context != NULL) ? context->mode : EDITOR_MODE_3D;

    view_draw_viewport(pixels, width, height, &vp_rect);
    editor_panels_draw_hierarchy(pixels, width, height, &hier_rect, sel_idx, ent_cnt);
    editor_panels_draw_inspector(pixels, width, height, &insp_rect, sel_idx, mode);
    editor_panels_draw_assets(pixels, width, height, &bottom_rect);

    if (context != NULL) {
        editor_panels_draw_cursor(pixels, width, height, (int32_t)context->mouse_x, (int32_t)context->mouse_y);
    }
    return ENGINE_RESULT_OK;
}

uint32_t editor_view_get_width(const EditorView *view)
{
    return (view != NULL) ? view->width : EDITOR_U32_ZERO;
}

uint32_t editor_view_get_height(const EditorView *view)
{
    return (view != NULL) ? view->height : EDITOR_U32_ZERO;
}
