#ifndef EDITOR_EDITOR_FONT_H
#define EDITOR_EDITOR_FONT_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "editor/editor_font_defs.h"

void editor_font_draw_char(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    char ch,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

void editor_font_draw_string(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const char *text,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

void editor_font_draw_uint32(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    uint32_t value,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

ENGINE_NODISCARD int32_t editor_font_string_width(
    const char *text,
    int32_t scale);

#endif
