#include "editor/editor_view.h"
#include <stddef.h>
#include <string.h>
#include "editor/editor_defs.h"
#include "memory/memory_defs.h"
#include "ui/ui_defs.h"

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

static void view_stroke_rect(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t color)
{
    view_fill_rect(pixels, fb_w, fb_h, rx, ry, rw, EDITOR_VIEW_ONE, color);
    view_fill_rect(pixels, fb_w, fb_h, rx, ry + rh - EDITOR_VIEW_ONE, rw, EDITOR_VIEW_ONE, color);
    view_fill_rect(pixels, fb_w, fb_h, rx, ry, EDITOR_VIEW_ONE, rh, color);
    view_fill_rect(pixels, fb_w, fb_h, rx + rw - EDITOR_VIEW_ONE, ry, EDITOR_VIEW_ONE, rh, color);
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
    int32_t cy)
{
    view_fill_rect(pixels, fb_w, fb_h, cx, cy - EDITOR_VIEW_GIZMO_LENGTH, EDITOR_VIEW_TWO, EDITOR_VIEW_GIZMO_LENGTH, EDITOR_COLOR_GIZMO_Y);
    view_fill_rect(pixels, fb_w, fb_h, cx, cy, EDITOR_VIEW_GIZMO_LENGTH, EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_X);
    view_fill_rect(pixels, fb_w, fb_h, cx - (EDITOR_VIEW_GIZMO_LENGTH / EDITOR_VIEW_TWO), cy + (EDITOR_VIEW_GIZMO_LENGTH / EDITOR_VIEW_TWO), EDITOR_VIEW_TWO, EDITOR_VIEW_GIZMO_LENGTH / EDITOR_VIEW_TWO, EDITOR_COLOR_GIZMO_Z);
    view_fill_rect(pixels, fb_w, fb_h, cx - EDITOR_VIEW_TWO, cy - EDITOR_VIEW_TWO, EDITOR_VIEW_PADDING - EDITOR_VIEW_ONE, EDITOR_VIEW_PADDING - EDITOR_VIEW_ONE, EDITOR_COLOR_ACCENT);
}

static void view_draw_panel(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    uint32_t accent_color)
{
    int32_t px = (int32_t)rect->x;
    int32_t py = (int32_t)rect->y;
    int32_t pw = (int32_t)rect->width;
    int32_t ph = (int32_t)rect->height;
    view_fill_rect(pixels, fb_w, fb_h, px, py, pw, ph, EDITOR_COLOR_PANEL_BG);
    view_fill_rect(pixels, fb_w, fb_h, px, py, pw, EDITOR_VIEW_BAR_HEIGHT, EDITOR_COLOR_PANEL_HEADER);
    view_fill_rect(pixels, fb_w, fb_h, px, py, pw, EDITOR_VIEW_TWO, accent_color);
    view_stroke_rect(pixels, fb_w, fb_h, px, py, pw, ph, EDITOR_COLOR_BORDER);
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

    uint32_t bar_color = (context != NULL && context->is_playing) ? EDITOR_COLOR_PLAY : EDITOR_COLOR_ACCENT;
    view_fill_rect(pixels, width, height, EDITOR_VIEW_ZERO, EDITOR_VIEW_ZERO, (int32_t)width, EDITOR_VIEW_BAR_HEIGHT, bar_color);

    UiRect vp_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_VIEWPORT);
    UiRect hier_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_HIERARCHY);
    UiRect insp_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_INSPECTOR);
    UiRect asset_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_ASSETS);
    UiRect cons_rect = view_get_panel_rect(&view->dockspace, EDITOR_PANEL_ID_CONSOLE);

    view_draw_grid(pixels, width, height, &vp_rect);
    view_draw_panel(pixels, width, height, &hier_rect, EDITOR_COLOR_ACCENT);
    view_draw_panel(pixels, width, height, &insp_rect, EDITOR_COLOR_ACCENT);
    view_draw_panel(pixels, width, height, &asset_rect, EDITOR_COLOR_TEXT_DIM);
    view_draw_panel(pixels, width, height, &cons_rect, EDITOR_COLOR_TEXT_DIM);

    int32_t gizmo_cx = (int32_t)(vp_rect.x + (vp_rect.width / (float)EDITOR_VIEW_TWO));
    int32_t gizmo_cy = (int32_t)(vp_rect.y + (vp_rect.height / (float)EDITOR_VIEW_TWO));
    view_draw_gizmo(pixels, width, height, gizmo_cx, gizmo_cy);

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
