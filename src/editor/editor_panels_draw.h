#ifndef EDITOR_EDITOR_PANELS_DRAW_H
#define EDITOR_EDITOR_PANELS_DRAW_H

#include <stdint.h>
#include "editor/editor_defs.h"
#include "editor/editor_panels_draw_defs.h"
#include "ui/ui_defs.h"

void editor_panels_draw_hierarchy(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    uint32_t selected_index,
    uint32_t count);

void editor_panels_draw_inspector(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    uint32_t selected_index,
    EditorMode mode);

void editor_panels_draw_assets(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect);

void editor_panels_draw_console(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect);

void editor_panels_draw_cursor(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t mouse_x,
    int32_t mouse_y);

#endif
