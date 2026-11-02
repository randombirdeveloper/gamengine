#ifndef GAME_DUNGEON_FONT_H
#define GAME_DUNGEON_FONT_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/dungeon_font_defs.h"

void dungeon_font_draw_char(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    char ch,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

void dungeon_font_draw_string(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const char *text,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

void dungeon_font_draw_codepoint(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h,
    uint32_t codepoint, int32_t dest_x, int32_t dest_y, uint32_t color, int32_t scale);

void dungeon_font_draw_uint32(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    uint32_t value,
    int32_t dest_x,
    int32_t dest_y,
    uint32_t color,
    int32_t scale);

ENGINE_NODISCARD int32_t dungeon_font_string_width(
    const char *text,
    int32_t scale);

#endif
