#ifndef GAME_DUNGEON_UI_H
#define GAME_DUNGEON_UI_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/dungeon_game.h"
#include "game/dungeon_ui_defs.h"

void dungeon_ui_render_hud(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const DungeonGame *game);

void dungeon_ui_render_victory(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const DungeonGame *game,
    float elapsed_time);

void dungeon_ui_render_game_over(
    uint32_t *pixels,
    uint32_t screen_w,
    uint32_t screen_h,
    const DungeonGame *game,
    float elapsed_time);

#endif
