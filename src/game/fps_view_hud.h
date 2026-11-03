#ifndef GAME_FPS_VIEW_HUD_H
#define GAME_FPS_VIEW_HUD_H

#include <stdbool.h>
#include <stdint.h>
#include "game/fps_hud_model.h"
#include "game/fps_player.h"
#include "game/fps_view_defs.h"
#include "game/fps_view_raster.h"
#include "game/fps_weapon.h"
#include "game/fps_hud_texts.h"

void fps_view_hud_draw_crosshair(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    bool hit_marker);

void fps_view_hud_draw_crosshair_gap(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    bool hit_marker,
    int32_t gap);

void fps_view_hud_draw_status(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    const FpsPlayer *player,
    const FpsWeaponInventory *weapons,
    uint32_t score,
    uint32_t kills, const FpsHudTexts *texts);

void fps_view_hud_draw_enemy_health(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 pos,
    uint32_t hp,
    uint32_t max_hp);

void fps_view_hud_draw_enemy_bars(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    const FpsHudEnemyBar *bars,
    uint32_t bar_count);

void fps_view_hud_draw_banner(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    bool is_victory,
    bool is_game_over, const FpsHudTexts *texts);

void fps_view_hud_draw_pause_menu(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height, const FpsHudTexts *texts);

void fps_view_hud_draw_tooltip(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    const FpsInteractionTooltip *tooltip);

#endif
