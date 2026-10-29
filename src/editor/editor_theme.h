#ifndef EDITOR_EDITOR_THEME_H
#define EDITOR_EDITOR_THEME_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "editor/editor_theme_defs.h"
#include "ui/ui_defs.h"

void editor_theme_fill_rect(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    uint32_t color);

void editor_theme_draw_panel_frame(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    const UiRect *rect,
    const char *title,
    bool is_active);

void editor_theme_draw_tab(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    const char *title,
    bool is_active);

void editor_theme_draw_input_box(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    int32_t h,
    const char *label,
    const char *value);

void editor_theme_draw_foldout_header(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t x,
    int32_t y,
    int32_t w,
    const char *title,
    bool is_expanded);

#endif
