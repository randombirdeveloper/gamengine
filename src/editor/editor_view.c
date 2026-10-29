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
    view_fill_rect(pixels, fb_w, fb_h, EDITOR_VIEW_ZERO, EDITOR_VIEW_ZERO, (int32_t)fb_w, EDITOR_VIEW_BAR_HEIGHT, EDITOR_COLOR_TOOLBAR);
    view_fill_rect(pixels, fb_w, fb_h, EDITOR_VIEW_ZERO, EDITOR_VIEW_BAR_HEIGHT - EDITOR_VIEW_ONE, (int32_t)fb_w, EDITOR_VIEW_ONE, EDITOR_COLOR_BORDER);

    int32_t tx = EDITOR_VIEW_TB_PAD_X;
    int32_t ty = EDITOR_VIEW_TB_PAD_Y;
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_TITLE, tx, ty, EDITOR_COLOR_WHITE, EDITOR_VIEW_ONE);
    tx += editor_font_string_width(EDITOR_STR_TITLE, EDITOR_VIEW_ONE) + (EDITOR_VIEW_TB_PAD_X * EDITOR_VIEW_TWO);

    bool is_3d = (ctx != NULL && ctx->mode == EDITOR_MODE_3D);
    const char *mode_str = is_3d ? EDITOR_STR_MODE_3D : EDITOR_STR_MODE_2D;
    editor_font_draw_string(pixels, fb_w, fb_h, mode_str, tx, ty, EDITOR_COLOR_ACCENT, EDITOR_VIEW_ONE);
    tx += editor_font_string_width(mode_str, EDITOR_VIEW_ONE) + EDITOR_VIEW_TB_PAD_X;

    bool is_play = (ctx != NULL && ctx->is_playing);
    const char *play_str = is_play ? EDITOR_STR_PAUSE : EDITOR_STR_PLAY;
    uint32_t play_col = is_play ? EDITOR_COLOR_BTN_PAUSE : EDITOR_COLOR_BTN_PLAY;
    editor_font_draw_string(pixels, fb_w, fb_h, play_str, tx, ty, play_col, EDITOR_VIEW_ONE);
    tx += editor_font_string_width(play_str, EDITOR_VIEW_ONE) + EDITOR_VIEW_TB_PAD_X;

    const char *tool_str = EDITOR_STR_TOOL_SEL;
    if (ctx != NULL) {
        if (ctx->tool == EDITOR_TOOL_TRANSLATE) { tool_str = EDITOR_STR_TOOL_MOV; }
        else if (ctx->tool == EDITOR_TOOL_ROTATE) { tool_str = EDITOR_STR_TOOL_ROT; }
        else if (ctx->tool == EDITOR_TOOL_SCALE) { tool_str = EDITOR_STR_TOOL_SCL; }
    }
    editor_font_draw_string(pixels, fb_w, fb_h, tool_str, tx, ty, EDITOR_COLOR_TEXT, EDITOR_VIEW_ONE);

    int32_t help_w = editor_font_string_width(EDITOR_STR_HELP, EDITOR_VIEW_ONE);
    int32_t help_x = (int32_t)fb_w - help_w - EDITOR_VIEW_TB_PAD_X;
    if (help_x > tx) {
        editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_HELP, help_x, ty, EDITOR_COLOR_TEXT_DIM, EDITOR_VIEW_ONE);
    }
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

    for (int32_t gx = vx; gx < vx + vw; gx += EDITOR_VIEW_GRID_STEP) {
        view_fill_rect(pixels, fb_w, fb_h, gx, vy, EDITOR_VIEW_ONE, vh, EDITOR_COLOR_GRID);
    }
    for (int32_t gy = vy; gy < vy + vh; gy += EDITOR_VIEW_GRID_STEP) {
        view_fill_rect(pixels, fb_w, fb_h, vx, gy, vw, EDITOR_VIEW_ONE, EDITOR_COLOR_GRID);
    }
}

static void view_draw_gizmo(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t cx,
    int32_t cy,
    bool is_3d)
{
    view_fill_rect(pixels, fb_w, fb_h, cx, cy - EDITOR_VIEW_GIZMO_LENGTH, EDITOR_VIEW_TWO, EDITOR_VIEW_GIZMO_LENGTH, EDITOR_COLOR_GIZMO_Y);
    editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_Y, cx - EDITOR_VIEW_LETTER_OFF, cy - EDITOR_VIEW_GIZMO_LENGTH - (EDITOR_VIEW_LETTER_OFF * EDITOR_VIEW_TWO), EDITOR_COLOR_GIZMO_Y, EDITOR_VIEW_ONE);

    view_fill_rect(pixels, fb_w, fb_h, cx, cy, EDITOR_VIEW_GIZMO_LENGTH, EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_X);
    editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_X, cx + EDITOR_VIEW_GIZMO_LENGTH + EDITOR_VIEW_LETTER_OFF, cy - EDITOR_VIEW_LETTER_OFF, EDITOR_COLOR_GIZMO_X, EDITOR_VIEW_ONE);

    if (is_3d) {
        int32_t z_len = EDITOR_VIEW_GIZMO_LENGTH / EDITOR_VIEW_TWO;
        view_fill_rect(pixels, fb_w, fb_h, cx - z_len, cy + z_len, z_len, EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_Z);
        editor_font_draw_char(pixels, fb_w, fb_h, EDITOR_CHAR_Z, cx - z_len - (EDITOR_VIEW_LETTER_OFF * EDITOR_VIEW_TWO), cy + z_len, EDITOR_COLOR_GIZMO_Z, EDITOR_VIEW_ONE);
    }
    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_TWO, cy - EDITOR_VIEW_TWO, EDITOR_VIEW_PADDING - EDITOR_VIEW_ONE, EDITOR_VIEW_PADDING - EDITOR_VIEW_ONE, EDITOR_COLOR_ACCENT);
}

static void view_draw_viewport(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *vp,
    const EditorContext *ctx)
{
    view_draw_grid(pixels, fb_w, fb_h, vp);

    int32_t vx = (int32_t)vp->x;
    int32_t vy = (int32_t)vp->y;
    int32_t vw = (int32_t)vp->width;
    int32_t vh = (int32_t)vp->height;

    view_fill_rect(pixels, fb_w, fb_h, vx, vy, vw, PANELS_DRAW_HEADER_HEIGHT, PANELS_COLOR_HEADER_BG);
    view_fill_rect(pixels, fb_w, fb_h, vx, vy, vw, PANELS_DRAW_BORDER_THICK, EDITOR_COLOR_ACCENT);
    bool is_3d = (ctx != NULL && ctx->mode == EDITOR_MODE_3D);
    const char *vp_title = is_3d ? EDITOR_STR_VP_3D : EDITOR_STR_VP_2D;
    editor_font_draw_string(pixels, fb_w, fb_h, vp_title, vx + PANELS_DRAW_PAD_X, vy + PANELS_DRAW_PAD_Y, PANELS_COLOR_HEADER_TEXT, EDITOR_VIEW_ONE);

    int32_t cx = vx + (vw / EDITOR_VIEW_TWO);
    int32_t cy = vy + (vh / EDITOR_VIEW_TWO);

    int32_t pl_sz = EDITOR_VIEW_PLAYER_SZ;
    view_fill_rect(pixels, fb_w, fb_h, cx - (pl_sz / EDITOR_VIEW_TWO), cy - (pl_sz / EDITOR_VIEW_TWO), pl_sz, pl_sz, EDITOR_COLOR_PLAYER);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_PLAYER, cx - (pl_sz / EDITOR_VIEW_TWO), cy + (pl_sz / EDITOR_VIEW_TWO) + EDITOR_VIEW_TWO, EDITOR_COLOR_PLAYER, EDITOR_VIEW_ONE);

    int32_t lt_x = vx + vw - (EDITOR_VIEW_TB_PAD_X * EDITOR_VIEW_FOUR) - EDITOR_VIEW_LIGHT_SZ;
    int32_t lt_y = vy + PANELS_DRAW_HEADER_HEIGHT + (EDITOR_VIEW_TB_PAD_Y * EDITOR_VIEW_TWO);
    view_fill_rect(pixels, fb_w, fb_h, lt_x, lt_y, EDITOR_VIEW_LIGHT_SZ, EDITOR_VIEW_LIGHT_SZ, EDITOR_COLOR_LIGHT);
    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_LIGHT, lt_x - (EDITOR_VIEW_TB_PAD_X * EDITOR_VIEW_FOUR), lt_y + EDITOR_VIEW_LIGHT_SZ + EDITOR_VIEW_TWO, EDITOR_COLOR_LIGHT, EDITOR_VIEW_ONE);

    view_draw_gizmo(pixels, fb_w, fb_h, cx, cy, is_3d);

    editor_font_draw_string(pixels, fb_w, fb_h, EDITOR_STR_VP_INFO, vx + PANELS_DRAW_PAD_X, vy + vh - PANELS_DRAW_HEADER_HEIGHT, EDITOR_COLOR_TEXT_DIM, EDITOR_VIEW_ONE);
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
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_register_panel(&v->dockspace, EDITOR_PANEL_ID_VIEWPORT, EDITOR_VIEW_NAME_VIEWPORT, EDITOR_DOCK_SLOT_CENTER);
    }
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_register_panel(&v->dockspace, EDITOR_PANEL_ID_HIERARCHY, EDITOR_VIEW_NAME_HIERARCHY, EDITOR_DOCK_SLOT_LEFT);
    }
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_register_panel(&v->dockspace, EDITOR_PANEL_ID_INSPECTOR, EDITOR_VIEW_NAME_INSPECTOR, EDITOR_DOCK_SLOT_RIGHT);
    }
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_register_panel(&v->dockspace, EDITOR_PANEL_ID_ASSETS, EDITOR_VIEW_NAME_ASSETS, EDITOR_DOCK_SLOT_BOTTOM);
    }
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_register_panel(&v->dockspace, EDITOR_PANEL_ID_CONSOLE, EDITOR_VIEW_NAME_CONSOLE, EDITOR_DOCK_SLOT_BOTTOM);
    }
    if (res == ENGINE_RESULT_OK) {
        res = editor_dockspace_recalculate(&v->dockspace);
    }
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
    UiRect asset_rect = bottom_rect;
    UiRect cons_rect = bottom_rect;
    float half_w = bottom_rect.width * EDITOR_F32_HALF;
    asset_rect.width = half_w;
    cons_rect.x = bottom_rect.x + half_w;
    cons_rect.width = bottom_rect.width - half_w;

    uint32_t sel_idx = (context != NULL && context->has_selection) ? context->selected_entity.slot_index : EDITOR_VIEW_TWO;
    EditorMode mode = (context != NULL) ? context->mode : EDITOR_MODE_2D;

    view_draw_viewport(pixels, width, height, &vp_rect, context);
    editor_panels_draw_hierarchy(pixels, width, height, &hier_rect, sel_idx);
    editor_panels_draw_inspector(pixels, width, height, &insp_rect, sel_idx, mode);
    editor_panels_draw_assets(pixels, width, height, &asset_rect);
    editor_panels_draw_console(pixels, width, height, &cons_rect);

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
