#ifndef GAME_DUNGEON_SPRITE_H
#define GAME_DUNGEON_SPRITE_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/dungeon_sprite_defs.h"

ENGINE_NODISCARD uint32_t dungeon_sprite_compute_frame(
    float anim_timer,
    bool is_moving,
    bool is_attacking);

void dungeon_sprite_draw(
    uint32_t *pixels,
    uint32_t fb_width,
    uint32_t fb_height,
    uint32_t sprite_type,
    int32_t center_x,
    int32_t center_y,
    uint32_t frame,
    bool flip_x,
    uint32_t enchant_glow);

void dungeon_sprite_draw_knight(
    uint32_t *pixels,
    uint32_t fb_width,
    uint32_t fb_height,
    int32_t center_x,
    int32_t center_y,
    uint32_t frame,
    bool flip_x,
    uint32_t enchant_glow,
    uint32_t weapon_tier,
    uint32_t combo_step);

#endif
