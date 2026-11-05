#include "game/fps_view_hud.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/dungeon_font.h"

static const char *hud_weapon_name(uint32_t weapon_type, const FpsHudTexts *texts)
{
    if (weapon_type == FPS_WEAPON_P90) { return fps_hud_text(texts, FPS_HUD_P90); }
    if (weapon_type == FPS_WEAPON_GLOCK) { return fps_hud_text(texts, FPS_HUD_GLOCK); }
    if (weapon_type == FPS_WEAPON_KNIFE) { return fps_hud_text(texts, FPS_HUD_KNIFE); }
    if (weapon_type == FPS_WEAPON_SHOTGUN) { return fps_hud_text(texts, FPS_HUD_SHOTGUN); }
    if (weapon_type == FPS_WEAPON_SNIPER) { return fps_hud_text(texts, FPS_HUD_SNIPER); }
    return fps_hud_text(texts, FPS_HUD_AK47);
}

static const char *hud_stance_name(uint32_t stance, const FpsHudTexts *texts)
{
    if (stance == FPS_STANCE_CROUCH) { return fps_hud_text(texts, FPS_HUD_CROUCH); }
    if (stance == FPS_STANCE_PRONE) { return fps_hud_text(texts, FPS_HUD_PRONE); }
    if (stance == FPS_STANCE_SNEAK) { return fps_hud_text(texts, FPS_HUD_SNEAK); }
    return fps_hud_text(texts, FPS_HUD_STAND);
}

static void hud_fill_rect(
    uint32_t *pixels, uint32_t width, uint32_t height,
    int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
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
    uint32_t *pixels, uint32_t width, uint32_t height,
    int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t color)
{
    hud_fill_rect(pixels, width, height, rx, ry, rw, (int32_t)COUNT_ONE, color);
    hud_fill_rect(pixels, width, height, rx, ry + rh - (int32_t)COUNT_ONE, rw, (int32_t)COUNT_ONE, color);
    hud_fill_rect(pixels, width, height, rx, ry, (int32_t)COUNT_ONE, rh, color);
    hud_fill_rect(pixels, width, height, rx + rw - (int32_t)COUNT_ONE, ry, (int32_t)COUNT_ONE, rh, color);
}

void fps_view_hud_draw_crosshair(uint32_t *pixels, uint32_t width, uint32_t height, bool hit_marker)
{
    fps_view_hud_draw_crosshair_gap(pixels, width, height, hit_marker, FPS_VIEW_CROSSHAIR_GAP);
}

void fps_view_hud_draw_crosshair_gap(uint32_t *pixels, uint32_t width, uint32_t height, bool hit_marker, int32_t gap)
{
    if (pixels == NULL || width == U32_ZERO || height == U32_ZERO) { return; }
    int32_t cx = (int32_t)(width / U32_TWO);
    int32_t cy = (int32_t)(height / U32_TWO);
    uint32_t col = hit_marker ? FPS_VIEW_COLOR_HITMARKER : FPS_VIEW_COLOR_CROSSHAIR;

    hud_fill_rect(pixels, width, height, cx - gap - FPS_VIEW_CROSSHAIR_SIZE, cy - (int32_t)COUNT_ONE, FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, col);
    hud_fill_rect(pixels, width, height, cx + gap, cy - (int32_t)COUNT_ONE, FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, col);
    hud_fill_rect(pixels, width, height, cx - (int32_t)COUNT_ONE, cy - gap - FPS_VIEW_CROSSHAIR_SIZE, (int32_t)COUNT_TWO, FPS_VIEW_CROSSHAIR_SIZE, col);
    hud_fill_rect(pixels, width, height, cx - (int32_t)COUNT_ONE, cy + gap, (int32_t)COUNT_TWO, FPS_VIEW_CROSSHAIR_SIZE, col);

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
    uint32_t *pixels, uint32_t width, uint32_t height,
    const FpsPlayer *player, const FpsWeaponInventory *weapons,
    uint32_t score, uint32_t kills, const FpsHudTexts *texts)
{
    if (pixels == NULL || player == NULL || weapons == NULL || weapons->active_slot >= FPS_WEAPON_COUNT ||
        width < FPS_VIEW_MIN_HUD_W || height < FPS_VIEW_MIN_HUD_H) {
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

    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_HP), left_x + FPS_VIEW_HUD_PAD_4, top_y + FPS_VIEW_HUD_TXT_HP_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_uint32(pixels, width, height, hp, left_x + FPS_VIEW_HUD_TXT_HP_X, top_y + FPS_VIEW_HUD_TXT_HP_Y, FPS_VIEW_COLOR_HP_BAR, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_string(pixels, width, height, hud_stance_name(player->stance, texts), left_x + FPS_VIEW_HUD_TXT_STANCE_X, top_y + FPS_VIEW_HUD_TXT_NAME_Y, stance_col, DUNGEON_FONT_SCALE_ONE);

    int32_t rx = (int32_t)width - FPS_VIEW_HUD_RIGHT_W - (int32_t)FPS_VIEW_HUD_MARGIN;
    int32_t ry = (int32_t)height - FPS_VIEW_HUD_RIGHT_H - (int32_t)FPS_VIEW_HUD_MARGIN;

    hud_fill_rect(pixels, width, height, rx, ry, FPS_VIEW_HUD_RIGHT_W, FPS_VIEW_HUD_RIGHT_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, rx, ry, FPS_VIEW_HUD_RIGHT_W, FPS_VIEW_HUD_RIGHT_H, FPS_VIEW_COLOR_CARD_BORDER);

    const FpsWeaponSlot *active_w = &weapons->slots[weapons->active_slot];
    uint32_t mag_cap = (weapons->active_slot == FPS_WEAPON_P90) ? FPS_P90_MAG_CAP : ((weapons->active_slot == FPS_WEAPON_GLOCK) ? FPS_GLOCK_MAG_CAP : ((weapons->active_slot == FPS_WEAPON_SHOTGUN) ? FPS_SHOTGUN_MAG_CAP : ((weapons->active_slot == FPS_WEAPON_SNIPER) ? FPS_SNIPER_MAG_CAP : FPS_AK47_MAG_CAP)));
    int32_t mag_w = (int32_t)((float)(FPS_VIEW_HUD_RIGHT_W - FPS_VIEW_HUD_PAD_24) * ((float)active_w->current_mag / (float)mag_cap));
    hud_fill_rect(pixels, width, height, rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_AMMO_Y, FPS_VIEW_HUD_RIGHT_W - FPS_VIEW_HUD_PAD_24, FPS_VIEW_HUD_AMMO_H, FPS_VIEW_COLOR_BAR_BG);
    hud_fill_rect(pixels, width, height, rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_AMMO_Y, mag_w, FPS_VIEW_HUD_AMMO_H, FPS_VIEW_COLOR_ARMOR_BAR);

    for (uint32_t s = U32_ZERO; s < FPS_WEAPON_COUNT; s += U32_ONE) {
        int32_t slot_x = rx + FPS_VIEW_HUD_PAD_12 + (int32_t)s * FPS_VIEW_HUD_SLOT_STEP;
        uint32_t slot_col = (s == weapons->active_slot) ? FPS_VIEW_COLOR_STANCE_STAND : FPS_VIEW_COLOR_SLOT_INACTIVE;
        hud_fill_rect(pixels, width, height, slot_x, ry + FPS_VIEW_HUD_SLOT_Y, FPS_VIEW_HUD_SLOT_W, FPS_VIEW_HUD_SLOT_H, slot_col);
    }

    dungeon_font_draw_string(pixels, width, height, hud_weapon_name(weapons->active_slot, texts), rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_PAD_4, FPS_VIEW_COLOR_TEXT_YELLOW, DUNGEON_FONT_SCALE_ONE);
    if (active_w->is_reloading) {
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_RELOADING), rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_RED, DUNGEON_FONT_SCALE_ONE);
    } else if (weapons->active_slot == FPS_WEAPON_KNIFE) {
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_MELEE), rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    } else {
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_AMMO), rx + FPS_VIEW_HUD_PAD_12, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
        dungeon_font_draw_uint32(pixels, width, height, active_w->current_mag, rx + FPS_VIEW_HUD_TXT_AMMO_X, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_SLASH), rx + FPS_VIEW_HUD_TXT_SLASH_X, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
        dungeon_font_draw_uint32(pixels, width, height, active_w->reserve_ammo, rx + FPS_VIEW_HUD_TXT_RES_X, ry + FPS_VIEW_HUD_TXT_AMMO_Y, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
    }

    int32_t kx = (int32_t)width - FPS_VIEW_HUD_KILL_X_OFF;
    int32_t ky = (int32_t)FPS_VIEW_HUD_MARGIN;
    hud_fill_rect(pixels, width, height, kx, ky, FPS_VIEW_HUD_KILL_W, FPS_VIEW_HUD_KILL_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, kx, ky, FPS_VIEW_HUD_KILL_W, FPS_VIEW_HUD_KILL_H, FPS_VIEW_COLOR_CARD_BORDER);
    uint32_t pip_count = (kills > FPS_VIEW_HUD_KILL_PIP_MAX) ? FPS_VIEW_HUD_KILL_PIP_MAX : kills;
    for (uint32_t k = U32_ZERO; k < pip_count; k += U32_ONE) {
        hud_fill_rect(pixels, width, height, kx + (int32_t)COUNT_TWO + (int32_t)k * FPS_VIEW_HUD_KILL_PIP_STEP, ky + FPS_VIEW_HUD_PAD_12, FPS_VIEW_HUD_KILL_PIP_W, FPS_VIEW_HUD_KILL_PIP_H, FPS_VIEW_COLOR_HITMARKER);
    }
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_KILLS), kx + FPS_VIEW_HUD_PAD_4, ky + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_uint32(pixels, width, height, kills, kx + FPS_VIEW_HUD_TXT_AMMO_X, ky + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_TEXT_RED, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_SCORE), kx + FPS_VIEW_HUD_TXT_SCORE_X, ky + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_uint32(pixels, width, height, score, kx + FPS_VIEW_HUD_TXT_SCORE_VAL_X, ky + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_TEXT_YELLOW, DUNGEON_FONT_SCALE_ONE);

    int32_t hint_w = dungeon_font_string_width(fps_hud_text(texts, FPS_HUD_CONTROLS_HINT), DUNGEON_FONT_SCALE_ONE);
    int32_t hint_x = (int32_t)(width / U32_TWO) - hint_w / (int32_t)COUNT_TWO;
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_CONTROLS_HINT), hint_x, (int32_t)height - FPS_VIEW_HUD_BOTTOM_HINT_Y, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
}

void fps_view_hud_draw_enemy_health(
    uint32_t *pixels, float *depth_buffer, const FpsViewCamera *cam, Vec3 pos, uint32_t hp, uint32_t max_hp)
{
    if (pixels == NULL || depth_buffer == NULL || cam == NULL || max_hp == U32_ZERO) { return; }
    Vec3 head_pos = pos;
    head_pos.y += FPS_VIEW_ENEMY_BAR_HEAD_OFF;
    FpsViewProjVertex v = fps_view_raster_project(cam, head_pos);
    if (!v.valid || v.sz <= FPS_VIEW_DEPTH_NEAR_PLANE || v.sz > FPS_VIEW_ENEMY_BAR_MAX_DIST) { return; }

    int32_t bar_w = (int32_t)(FPS_VIEW_ENEMY_BAR_DIST_SCALE / (v.sz * FPS_VIEW_ENEMY_BAR_DIST_COEFF + FPS_VIEW_ENEMY_BAR_DIST_BASE));
    bar_w = (bar_w < FPS_VIEW_ENEMY_BAR_MIN_W) ? FPS_VIEW_ENEMY_BAR_MIN_W : ((bar_w > FPS_VIEW_ENEMY_BAR_MAX_W) ? FPS_VIEW_ENEMY_BAR_MAX_W : bar_w);
    int32_t bx = (int32_t)v.sx - bar_w / (int32_t)COUNT_TWO;
    int32_t by = (int32_t)v.sy - FPS_VIEW_ENEMY_BAR_H - (int32_t)COUNT_TWO;
    int32_t fill_w = (int32_t)((float)bar_w * ((float)hp / (float)max_hp));
    hud_fill_rect(pixels, cam->width, cam->height, bx - (int32_t)COUNT_ONE, by - (int32_t)COUNT_ONE, bar_w + (int32_t)COUNT_TWO, FPS_VIEW_ENEMY_BAR_H + (int32_t)COUNT_TWO, FPS_VIEW_COLOR_ENEMY_BAR_BORDER);
    hud_fill_rect(pixels, cam->width, cam->height, bx, by, bar_w, FPS_VIEW_ENEMY_BAR_H, FPS_VIEW_COLOR_ENEMY_BAR_BG);
    hud_fill_rect(pixels, cam->width, cam->height, bx, by, fill_w, FPS_VIEW_ENEMY_BAR_H, FPS_VIEW_COLOR_HITMARKER);
}

void fps_view_hud_draw_enemy_bars(
    uint32_t *pixels, uint32_t width, uint32_t height, const FpsHudEnemyBar *bars, uint32_t bar_count)
{
    if (pixels == NULL || bars == NULL || width == U32_ZERO || height == U32_ZERO) { return; }
    for (uint32_t i = U32_ZERO; i < bar_count; i += U32_ONE) {
        const FpsHudEnemyBar *bar = &bars[i];
        if (!bar->is_visible) { continue; }
        int32_t bx = (int32_t)bar->screen_x;
        int32_t by = (int32_t)bar->screen_y;
        int32_t bw = (int32_t)bar->bar_width;
        int32_t bh = (int32_t)bar->bar_height;
        int32_t fw = (int32_t)bar->fill_width;
        hud_fill_rect(pixels, width, height, bx - (int32_t)COUNT_ONE, by - (int32_t)COUNT_ONE, bw + (int32_t)COUNT_TWO, bh + (int32_t)COUNT_TWO, FPS_HUD_COLOR_BAR_BORDER);
        hud_fill_rect(pixels, width, height, bx, by, bw, bh, FPS_HUD_COLOR_BAR_BG);
        if (bar->trail_width > bar->fill_width) {
            hud_fill_rect(pixels, width, height, bx, by, (int32_t)bar->trail_width, bh, FPS_HUD_COLOR_BAR_TRAIL);
        }
        hud_fill_rect(pixels, width, height, bx, by, fw, bh, bar->fill_color);
    }
}

void fps_view_hud_draw_banner(
    uint32_t *pixels, uint32_t width, uint32_t height, bool is_victory, bool is_game_over, const FpsHudTexts *texts)
{
    if (pixels == NULL || (!is_victory && !is_game_over)) { return; }
    int32_t bx = (int32_t)(width / U32_TWO) - FPS_VIEW_BANNER_W / (int32_t)COUNT_TWO;
    int32_t by = (int32_t)(height / U32_TWO) - FPS_VIEW_BANNER_H / (int32_t)COUNT_TWO;
    hud_fill_rect(pixels, width, height, bx, by, FPS_VIEW_BANNER_W, FPS_VIEW_BANNER_H, FPS_VIEW_COLOR_BANNER_BG);
    uint32_t border_col = is_victory ? FPS_VIEW_COLOR_HP_BAR : FPS_VIEW_COLOR_HITMARKER;
    hud_stroke_rect(pixels, width, height, bx, by, FPS_VIEW_BANNER_W, FPS_VIEW_BANNER_H, border_col);
    hud_stroke_rect(pixels, width, height, bx + (int32_t)COUNT_TWO, by + (int32_t)COUNT_TWO, FPS_VIEW_BANNER_W - (int32_t)FPS_VIEW_CROSSHAIR_GAP, FPS_VIEW_BANNER_H - (int32_t)FPS_VIEW_CROSSHAIR_GAP, border_col);

    int32_t stripe_w = is_victory ? (FPS_VIEW_BANNER_W - FPS_VIEW_BANNER_VICTORY_PAD) : (FPS_VIEW_BANNER_W - FPS_VIEW_BANNER_OVER_PAD);
    hud_fill_rect(pixels, width, height, bx + (int32_t)FPS_VIEW_HUD_HP_Y, by + FPS_VIEW_BANNER_STRIPE_Y, stripe_w, FPS_VIEW_BANNER_STRIPE_H, border_col);
    if (is_victory) {
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_VICTORY_TITLE), bx + FPS_VIEW_BANNER_VIC_TITLE_X, by + FPS_VIEW_BANNER_TEXT_TITLE_Y, FPS_VIEW_COLOR_TEXT_GREEN, DUNGEON_FONT_SCALE_TWO);
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_VICTORY_SUB), bx + FPS_VIEW_BANNER_VIC_SUB_X, by + FPS_VIEW_BANNER_TEXT_SUB_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    } else {
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_GAMEOVER_TITLE), bx + FPS_VIEW_BANNER_OVER_TITLE_X, by + FPS_VIEW_BANNER_TEXT_TITLE_Y, FPS_VIEW_COLOR_TEXT_RED, DUNGEON_FONT_SCALE_TWO);
        dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_GAMEOVER_SUB), bx + FPS_VIEW_BANNER_OVER_SUB_X, by + FPS_VIEW_BANNER_TEXT_SUB_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    }
}

void fps_view_hud_draw_pause_menu(uint32_t *pixels, uint32_t width, uint32_t height, const FpsHudTexts *texts)
{
    if (pixels == NULL || width < FPS_VIEW_MIN_HUD_W || height < FPS_VIEW_MIN_HUD_H) { return; }
    int32_t px = (int32_t)(width / U32_TWO) - FPS_VIEW_PAUSE_MENU_W / (int32_t)COUNT_TWO;
    int32_t py = (int32_t)(height / U32_TWO) - FPS_VIEW_PAUSE_MENU_H / (int32_t)COUNT_TWO;
    hud_fill_rect(pixels, width, height, px, py, FPS_VIEW_PAUSE_MENU_W, FPS_VIEW_PAUSE_MENU_H, FPS_VIEW_COLOR_PAUSE_BG);
    hud_stroke_rect(pixels, width, height, px, py, FPS_VIEW_PAUSE_MENU_W, FPS_VIEW_PAUSE_MENU_H, FPS_VIEW_COLOR_CARD_BORDER);

    int32_t title_w = dungeon_font_string_width(fps_hud_text(texts, FPS_HUD_PAUSE_TITLE), DUNGEON_FONT_SCALE_TWO);
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_PAUSE_TITLE), px + (FPS_VIEW_PAUSE_MENU_W - title_w) / (int32_t)COUNT_TWO, py + FPS_VIEW_PAUSE_TITLE_Y, FPS_VIEW_COLOR_TEXT_YELLOW, DUNGEON_FONT_SCALE_TWO);

    int32_t opt_x = px + FPS_VIEW_PAUSE_OPT_X_OFF;
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_PAUSE_RESUME), opt_x, py + FPS_VIEW_PAUSE_RESUME_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_PAUSE_RESTART), opt_x, py + FPS_VIEW_PAUSE_RESTART_Y, FPS_VIEW_COLOR_TEXT_WHITE, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_PAUSE_SLOTS), opt_x, py + FPS_VIEW_PAUSE_SLOTS_Y, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
    dungeon_font_draw_string(pixels, width, height, fps_hud_text(texts, FPS_HUD_CONTROLS_HINT), px + FPS_VIEW_PAUSE_HINT_X_OFF, py + FPS_VIEW_PAUSE_HINT_Y, FPS_VIEW_COLOR_TEXT_MUTED, DUNGEON_FONT_SCALE_ONE);
}

void fps_view_hud_draw_tooltip(
    uint32_t *pixels, uint32_t width, uint32_t height, const FpsInteractionTooltip *tooltip)
{
    if (pixels == NULL || tooltip == NULL || !tooltip->is_visible || width < FPS_VIEW_MIN_HUD_W || height < FPS_VIEW_MIN_HUD_H) {
        return;
    }
    int32_t tw = dungeon_font_string_width(tooltip->text, DUNGEON_FONT_SCALE_ONE);
    if (tw <= I32_ZERO) { return; }
    int32_t box_w = tw + FPS_VIEW_TOOLTIP_PAD_X * (int32_t)COUNT_TWO;
    int32_t bx = (int32_t)(width / U32_TWO) - box_w / (int32_t)COUNT_TWO;
    int32_t by = (int32_t)(height / U32_TWO) + FPS_VIEW_TOOLTIP_Y_OFF;
    uint32_t text_col = tooltip->is_available ? FPS_VIEW_COLOR_TEXT_YELLOW : FPS_VIEW_COLOR_TEXT_RED;
    hud_fill_rect(pixels, width, height, bx, by, box_w, FPS_VIEW_TOOLTIP_H, FPS_VIEW_COLOR_CARD_BG);
    hud_stroke_rect(pixels, width, height, bx, by, box_w, FPS_VIEW_TOOLTIP_H, FPS_VIEW_COLOR_CARD_BORDER);
    dungeon_font_draw_string(pixels, width, height, tooltip->text, bx + FPS_VIEW_TOOLTIP_PAD_X, by + FPS_VIEW_TOOLTIP_PAD_Y, text_col, DUNGEON_FONT_SCALE_ONE);
}
