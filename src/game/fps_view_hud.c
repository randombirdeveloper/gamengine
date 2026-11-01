#include "game/fps_view_hud.h"
#include <string.h>
#include "core/core_defs.h"

static void hud_fill_rect(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t color)
{
    int32_t x0 = (rx < I32_ZERO) ? I32_ZERO : rx;
    int32_t y0 = (ry < I32_ZERO) ? I32_ZERO : ry;
    int32_t x1 = (rx + rw > (int32_t)width) ? (int32_t)width : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)height) ? (int32_t)height : (ry + rh);
    for (int32_t py = y0; py < y1; py++) {
        uint32_t row = (uint32_t)py * width;
        for (int32_t px = x0; px < x1; px++) {
            pixels[row + (uint32_t)px] = color;
        }
    }
}

static void hud_stroke_rect(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    int32_t rx,
    int32_t ry,
    int32_t rw,
    int32_t rh,
    uint32_t color)
{
    hud_fill_rect(pixels, width, height, rx, ry, rw, (int32_t)COUNT_ONE, color);
    hud_fill_rect(pixels, width, height, rx, ry + rh - (int32_t)COUNT_ONE, rw, (int32_t)COUNT_ONE, color);
    hud_fill_rect(pixels, width, height, rx, ry, (int32_t)COUNT_ONE, rh, color);
    hud_fill_rect(pixels, width, height, rx + rw - (int32_t)COUNT_ONE, ry, (int32_t)COUNT_ONE, rh, color);
}

void fps_view_hud_draw_crosshair(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    bool hit_marker)
{
    if (pixels == NULL || width == U32_ZERO || height == U32_ZERO) {
        return;
    }
    int32_t cx = (int32_t)(width / U32_TWO);
    int32_t cy = (int32_t)(height / U32_TWO);
    uint32_t col = hit_marker ? FPS_VIEW_COLOR_HITMARKER : FPS_VIEW_COLOR_CROSSHAIR;

    hud_fill_rect(pixels, width, height, cx - FPS_VIEW_CROSSHAIR_GAP - FPS_VIEW_CROSSHAIR_SIZE, cy - (int32_t)COUNT_ONE, FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, col);
    hud_fill_rect(pixels, width, height, cx + FPS_VIEW_CROSSHAIR_GAP, cy - (int32_t)COUNT_ONE, FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, col);
    hud_fill_rect(pixels, width, height, cx - (int32_t)COUNT_ONE, cy - FPS_VIEW_CROSSHAIR_GAP - FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, FPS_VIEW_CROSSHAIR_SIZE, col);
    hud_fill_rect(pixels, width, height, cx - (int32_t)COUNT_ONE, cy + FPS_VIEW_CROSSHAIR_GAP, (int32_t)COUNT_TWO, FPS_VIEW_CROSSHAIR_SIZE, col);

    if (hit_marker) {
        for (int32_t i = FPS_VIEW_CROSSHAIR_HIT_MIN; i <= FPS_VIEW_CROSSHAIR_HIT_MAX; i++) {
            hud_fill_rect(pixels, width, height, cx - i, cy - i, (int32_t)COUNT_TWO, (int32_t)COUNT_TWO, FPS_VIEW_COLOR_HITMARKER);
            hud_fill_rect(pixels, width, height, cx + i, cy - i, (int32_t)COUNT_TWO, (int32_t)COUNT_TWO, FPS_VIEW_COLOR_HITMARKER);
            hud_fill_rect(pixels, width, height, cx - i, cy + i, (int32_t)COUNT_TWO, (int32_t)COUNT_TWO, FPS_VIEW_COLOR_HITMARKER);
            hud_fill_rect(pixels, width, height, cx + i, cy + i, (int32_t)COUNT_TWO, (int32_t)COUNT_TWO, FPS_VIEW_COLOR_HITMARKER);
        }
    }
}

void fps_view_hud_draw_status(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    const FpsPlayer *player,
    const FpsWeaponInventory *weapons,
    uint32_t score,
    uint32_t kills)
{
    if (pixels == NULL || player == NULL || weapons == NULL || width < FPS_VIEW_MIN_HUD_W || height < FPS_VIEW_MIN_HUD_H) {
        return;
    }
    int32_t left_x = (int32_t)FPS_VIEW_HUD_MARGIN;
    int32_t top_y = (int32_t)FPS_VIEW_HUD_MARGIN;
    int32_t card_w = (int32_t)FPS_VIEW_BAR_WIDTH + FPS_VIEW_HUD_CARD_PAD;

    hud_fill_rect(pixels, width, height, left_x, top_y, card_w, FPS_VIEW_HUD_CARD_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, left_x, top_y, card_w, FPS_VIEW_HUD_CARD_H, FPS_VIEW_COLOR_CARD_BORDER);

    uint32_t hp = (player->health > FPS_PLAYER_MAX_HEALTH) ? FPS_PLAYER_MAX_HEALTH : player->health;
    int32_t hp_fill = (int32_t)((float)FPS_VIEW_BAR_WIDTH * ((float)hp / (float)FPS_PLAYER_MAX_HEALTH));
    hud_fill_rect(pixels, width, height, left_x + (int32_t)COUNT_TWO, top_y + FPS_VIEW_HUD_HP_Y, (int32_t)FPS_VIEW_BAR_WIDTH, (int32_t)FPS_VIEW_BAR_HEIGHT, FPS_VIEW_COLOR_BAR_BG);
    hud_fill_rect(pixels, width, height, left_x + (int32_t)COUNT_TWO, top_y + FPS_VIEW_HUD_HP_Y, hp_fill, (int32_t)FPS_VIEW_BAR_HEIGHT, FPS_VIEW_COLOR_HP_BAR);

    float noise_ratio = player->noise_radius / FPS_NOISE_GUNFIRE;
    noise_ratio = (noise_ratio > FPS_VIEW_F32_ONE) ? FPS_VIEW_F32_ONE : noise_ratio;
    int32_t sta_fill = (int32_t)((float)FPS_VIEW_BAR_WIDTH * noise_ratio);
    hud_fill_rect(pixels, width, height, left_x + (int32_t)COUNT_TWO, top_y + FPS_VIEW_HUD_STA_Y, (int32_t)FPS_VIEW_BAR_WIDTH, (int32_t)FPS_VIEW_BAR_HEIGHT, FPS_VIEW_COLOR_BAR_BG);
    hud_fill_rect(pixels, width, height, left_x + (int32_t)COUNT_TWO, top_y + FPS_VIEW_HUD_STA_Y, sta_fill, (int32_t)FPS_VIEW_BAR_HEIGHT, FPS_VIEW_COLOR_STAMINA_BAR);

    uint32_t stance_col = (player->stance == FPS_STANCE_STAND) ? FPS_VIEW_COLOR_STANCE_STAND : ((player->stance == FPS_STANCE_CROUCH) ? FPS_VIEW_COLOR_STANCE_CROUCH : FPS_VIEW_COLOR_STANCE_PRONE);
    hud_fill_rect(pixels, width, height, left_x + (int32_t)COUNT_TWO, top_y + FPS_VIEW_HUD_STANCE_Y, FPS_VIEW_HUD_STANCE_W, FPS_VIEW_HUD_STANCE_H, stance_col);

    int32_t rx = (int32_t)width - FPS_VIEW_HUD_RIGHT_W - (int32_t)FPS_VIEW_HUD_MARGIN;
    int32_t ry = (int32_t)height - FPS_VIEW_HUD_RIGHT_H - (int32_t)FPS_VIEW_HUD_MARGIN;

    hud_fill_rect(pixels, width, height, rx, ry, FPS_VIEW_HUD_RIGHT_W, FPS_VIEW_HUD_RIGHT_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, rx, ry, FPS_VIEW_HUD_RIGHT_W, FPS_VIEW_HUD_RIGHT_H, FPS_VIEW_COLOR_CARD_BORDER);

    const FpsWeaponSlot *active_w = &weapons->slots[weapons->active_slot];
    uint32_t mag_cap = (weapons->active_slot == FPS_WEAPON_P90) ? FPS_P90_MAG_CAP : ((weapons->active_slot == FPS_WEAPON_GLOCK) ? FPS_GLOCK_MAG_CAP : ((weapons->active_slot == FPS_WEAPON_SHOTGUN) ? FPS_SHOTGUN_MAG_CAP : FPS_AK47_MAG_CAP));
    int32_t mag_w = (int32_t)((float)(FPS_VIEW_HUD_RIGHT_W - FPS_VIEW_HUD_PAD_24) * ((float)active_w->current_mag / (float)mag_cap));
    hud_fill_rect(pixels, width, height, rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_AMMO_Y, FPS_VIEW_HUD_RIGHT_W - FPS_VIEW_HUD_PAD_24, FPS_VIEW_HUD_AMMO_H, FPS_VIEW_COLOR_BAR_BG);
    hud_fill_rect(pixels, width, height, rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_AMMO_Y, mag_w, FPS_VIEW_HUD_AMMO_H, FPS_VIEW_COLOR_ARMOR_BAR);

    for (uint32_t s = U32_ZERO; s < FPS_WEAPON_COUNT; s += U32_ONE) {
        int32_t slot_x = rx + FPS_VIEW_HUD_PAD_12 + (int32_t)s * FPS_VIEW_HUD_SLOT_STEP;
        uint32_t slot_col = (s == weapons->active_slot) ? FPS_VIEW_COLOR_STANCE_STAND : FPS_VIEW_COLOR_SLOT_INACTIVE;
        hud_fill_rect(pixels, width, height, slot_x, ry + FPS_VIEW_HUD_SLOT_Y, FPS_VIEW_HUD_SLOT_W, FPS_VIEW_HUD_SLOT_H, slot_col);
    }

    int32_t kx = (int32_t)width - FPS_VIEW_HUD_KILL_X_OFF;
    int32_t ky = (int32_t)FPS_VIEW_HUD_MARGIN;
    hud_fill_rect(pixels, width, height, kx, ky, FPS_VIEW_HUD_KILL_W, FPS_VIEW_HUD_KILL_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, kx, ky, FPS_VIEW_HUD_KILL_W, FPS_VIEW_HUD_KILL_H, FPS_VIEW_COLOR_CARD_BORDER);
    uint32_t pip_count = (kills > FPS_VIEW_HUD_KILL_PIP_MAX) ? FPS_VIEW_HUD_KILL_PIP_MAX : kills;
    for (uint32_t k = U32_ZERO; k < pip_count; k += U32_ONE) {
        hud_fill_rect(pixels, width, height, kx + (int32_t)COUNT_TWO + (int32_t)k * FPS_VIEW_HUD_KILL_PIP_STEP, ky + FPS_VIEW_HUD_PAD_12, FPS_VIEW_HUD_KILL_PIP_W, FPS_VIEW_HUD_KILL_PIP_H, FPS_VIEW_COLOR_HITMARKER);
    }
    (void)score;
}

void fps_view_hud_draw_enemy_health(
    uint32_t *pixels,
    float *depth_buffer,
    const FpsViewCamera *cam,
    Vec3 pos,
    uint32_t hp,
    uint32_t max_hp)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL || max_hp == U32_ZERO) {
        return;
    }
    Vec3 head_pos = pos;
    head_pos.y += FPS_VIEW_ENEMY_BAR_HEAD_OFF;
    FpsViewProjVertex v = fps_view_raster_project(cam, head_pos);
    if (!v.valid || v.sz <= FPS_VIEW_DEPTH_NEAR_PLANE || v.sz > FPS_VIEW_ENEMY_BAR_MAX_DIST) {
        return;
    }

    int32_t bar_w = (int32_t)(FPS_VIEW_ENEMY_BAR_DIST_SCALE / (v.sz * FPS_VIEW_ENEMY_BAR_DIST_COEFF + FPS_VIEW_ENEMY_BAR_DIST_BASE));
    bar_w = (bar_w < FPS_VIEW_ENEMY_BAR_MIN_W) ? FPS_VIEW_ENEMY_BAR_MIN_W : ((bar_w > FPS_VIEW_ENEMY_BAR_MAX_W) ? FPS_VIEW_ENEMY_BAR_MAX_W : bar_w);
    int32_t bx = (int32_t)v.sx - bar_w / (int32_t)COUNT_TWO;
    int32_t by = (int32_t)v.sy - FPS_VIEW_ENEMY_BAR_H - (int32_t)COUNT_TWO;

    int32_t fill_w = (int32_t)((float)bar_w * ((float)hp / (float)max_hp));
    hud_fill_rect(pixels, cam->width, cam->height, bx - (int32_t)COUNT_ONE, by - (int32_t)COUNT_ONE, bar_w + (int32_t)COUNT_TWO, FPS_VIEW_ENEMY_BAR_H + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_ENEMY_BAR_BORDER);
    hud_fill_rect(pixels, cam->width, cam->height, bx, by, bar_w, FPS_VIEW_ENEMY_BAR_H, FPS_VIEW_COLOR_ENEMY_BAR_BG);
    hud_fill_rect(pixels, cam->width, cam->height, bx, by, fill_w, FPS_VIEW_ENEMY_BAR_H, FPS_VIEW_COLOR_HITMARKER);
}

void fps_view_hud_draw_banner(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    bool is_victory,
    bool is_game_over)
{
    if (pixels == NULL || (!is_victory && !is_game_over)) {
        return;
    }
    int32_t bx = (int32_t)(width / U32_TWO) - FPS_VIEW_BANNER_W / (int32_t)COUNT_TWO;
    int32_t by = (int32_t)(height / U32_TWO) - FPS_VIEW_BANNER_H / (int32_t)COUNT_TWO;

    hud_fill_rect(pixels, width, height, bx, by, FPS_VIEW_BANNER_W, FPS_VIEW_BANNER_H, FPS_VIEW_COLOR_BANNER_BG);
    uint32_t border_col = is_victory ? FPS_VIEW_COLOR_HP_BAR : FPS_VIEW_COLOR_HITMARKER;
    hud_stroke_rect(pixels, width, height, bx, by, FPS_VIEW_BANNER_W, FPS_VIEW_BANNER_H, border_col);
    hud_stroke_rect(pixels, width, height, bx + (int32_t)COUNT_TWO, by + (int32_t)COUNT_TWO, FPS_VIEW_BANNER_W - (int32_t)FPS_VIEW_CROSSHAIR_GAP, FPS_VIEW_BANNER_H - (int32_t)FPS_VIEW_CROSSHAIR_GAP, border_col);

    int32_t stripe_w = is_victory ? (FPS_VIEW_BANNER_W - FPS_VIEW_BANNER_VICTORY_PAD) : (FPS_VIEW_BANNER_W - FPS_VIEW_BANNER_OVER_PAD);
    hud_fill_rect(pixels, width, height, bx + (int32_t)FPS_VIEW_HUD_HP_Y, by + FPS_VIEW_BANNER_STRIPE_Y, stripe_w, FPS_VIEW_BANNER_STRIPE_H, border_col);
}