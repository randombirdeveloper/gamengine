#include "game/dungeon_ui.h"
#include "game/dungeon_font.h"
#include "game/dungeon_weapon.h"

static void ui_fill_rect(uint32_t *pixels, uint32_t sw, uint32_t sh, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t col)
{
    int32_t x0 = (rx < DUNGEON_UI_INT_0) ? DUNGEON_UI_INT_0 : rx;
    int32_t y0 = (ry < DUNGEON_UI_INT_0) ? DUNGEON_UI_INT_0 : ry;
    int32_t x1 = (rx + rw > (int32_t)sw) ? (int32_t)sw : (rx + rw);
    int32_t y1 = (ry + rh > (int32_t)sh) ? (int32_t)sh : (ry + rh);
    for (int32_t py = y0; py < y1; py += DUNGEON_UI_INT_1) {
        size_t row_start = (size_t)py * (size_t)sw;
        for (int32_t px = x0; px < x1; px += DUNGEON_UI_INT_1) {
            pixels[row_start + (size_t)px] = col;
        }
    }
}

static void ui_stroke_rect(uint32_t *pixels, uint32_t sw, uint32_t sh, int32_t rx, int32_t ry, int32_t rw, int32_t rh, uint32_t col)
{
    ui_fill_rect(pixels, sw, sh, rx, ry, rw, DUNGEON_UI_INT_1, col);
    ui_fill_rect(pixels, sw, sh, rx, ry + rh - DUNGEON_UI_INT_1, rw, DUNGEON_UI_INT_1, col);
    ui_fill_rect(pixels, sw, sh, rx, ry, DUNGEON_UI_INT_1, rh, col);
    ui_fill_rect(pixels, sw, sh, rx + rw - DUNGEON_UI_INT_1, ry, DUNGEON_UI_INT_1, rh, col);
}

static void ui_draw_card_frame(uint32_t *pixels, uint32_t sw, uint32_t sh, int32_t cx, int32_t cy, int32_t cw, int32_t ch)
{
    ui_fill_rect(pixels, sw, sh, cx, cy, cw, ch, DUNGEON_UI_HEX_CARD_BG);
    ui_stroke_rect(pixels, sw, sh, cx, cy, cw, ch, DUNGEON_UI_HEX_CARD_BORDER_DARK);
    ui_stroke_rect(pixels, sw, sh, cx + DUNGEON_UI_INT_1, cy + DUNGEON_UI_INT_1, cw - DUNGEON_UI_INT_2, ch - DUNGEON_UI_INT_2, DUNGEON_UI_HEX_CARD_BORDER);
    ui_stroke_rect(pixels, sw, sh, cx + DUNGEON_UI_INT_2, cy + DUNGEON_UI_INT_2, cw - DUNGEON_UI_INT_4, ch - DUNGEON_UI_INT_4, DUNGEON_UI_HEX_CARD_BORDER_LIGHT);
}

static void ui_draw_coin_icon(uint32_t *pixels, uint32_t sw, uint32_t sh, int32_t cx, int32_t cy)
{
    ui_fill_rect(pixels, sw, sh, cx + DUNGEON_UI_INT_2, cy, DUNGEON_UI_INT_6, DUNGEON_UI_INT_10, DUNGEON_UI_HEX_GOLD);
    ui_fill_rect(pixels, sw, sh, cx, cy + DUNGEON_UI_INT_2, DUNGEON_UI_INT_10, DUNGEON_UI_INT_6, DUNGEON_UI_HEX_GOLD);
    ui_fill_rect(pixels, sw, sh, cx + DUNGEON_UI_INT_2, cy + DUNGEON_UI_INT_2, DUNGEON_UI_INT_3, DUNGEON_UI_INT_3, DUNGEON_UI_HEX_GOLD_LIGHT);
    ui_fill_rect(pixels, sw, sh, cx + DUNGEON_UI_INT_5, cy + DUNGEON_UI_INT_5, DUNGEON_UI_INT_3, DUNGEON_UI_INT_3, DUNGEON_UI_HEX_GOLD_DARK);
}

static const char *get_weapon_tier_name(uint32_t tier)
{
    static const char *names[] = {
        DUNGEON_UI_STR_WPN_0, DUNGEON_UI_STR_WPN_1, DUNGEON_UI_STR_WPN_2,
        DUNGEON_UI_STR_WPN_3, DUNGEON_UI_STR_WPN_4
    };
    return (tier < DUNGEON_UI_U32_5) ? names[tier] : DUNGEON_UI_STR_WPN_4;
}

static uint32_t ui_get_enchant_hex(uint32_t enchant)
{
    static const uint32_t map[] = {
        DUNGEON_UI_HEX_ENCHANT_NONE, DUNGEON_UI_HEX_ENCHANT_FIRE,
        DUNGEON_UI_HEX_ENCHANT_ICE, DUNGEON_UI_HEX_ENCHANT_LIGHTNING,
        DUNGEON_UI_HEX_ENCHANT_POISON, DUNGEON_UI_HEX_ENCHANT_VOID
    };
    return (enchant < DUNGEON_UI_U32_6) ? map[enchant] : DUNGEON_UI_HEX_ENCHANT_NONE;
}

void dungeon_ui_render_hud(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h, const DungeonGame *game)
{
    if (pixels == NULL || game == NULL || screen_w == DUNGEON_UI_U32_0 || screen_h == DUNGEON_UI_U32_0) {
        return;
    }
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_HP_X - DUNGEON_UI_FRAME_PAD, DUNGEON_UI_HP_Y - DUNGEON_UI_FRAME_PAD, DUNGEON_UI_HP_W + (DUNGEON_UI_FRAME_PAD * DUNGEON_UI_INT_2), DUNGEON_UI_HP_H + (DUNGEON_UI_FRAME_PAD * DUNGEON_UI_INT_2), DUNGEON_UI_HEX_CARD_BG);
    ui_stroke_rect(pixels, screen_w, screen_h, DUNGEON_UI_HP_X - DUNGEON_UI_FRAME_PAD, DUNGEON_UI_HP_Y - DUNGEON_UI_FRAME_PAD, DUNGEON_UI_HP_W + (DUNGEON_UI_FRAME_PAD * DUNGEON_UI_INT_2), DUNGEON_UI_HP_H + (DUNGEON_UI_FRAME_PAD * DUNGEON_UI_INT_2), DUNGEON_UI_HEX_HP_BORDER);
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_HP_X, DUNGEON_UI_HP_Y, DUNGEON_UI_HP_W, DUNGEON_UI_HP_H, DUNGEON_UI_HEX_HP_TRACK);
    float hp_ratio = (game->player.max_health > DUNGEON_UI_F32_ZERO) ? (game->player.health / game->player.max_health) : DUNGEON_UI_F32_ZERO;
    if (hp_ratio > DUNGEON_UI_F32_ONE) {
        hp_ratio = DUNGEON_UI_F32_ONE;
    }
    int32_t fill_w = (int32_t)(hp_ratio * (float)DUNGEON_UI_HP_W);
    if (fill_w > DUNGEON_UI_INT_0) {
        ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_HP_X, DUNGEON_UI_HP_Y, fill_w, DUNGEON_UI_HP_H, DUNGEON_UI_HEX_HP_GREEN);
        ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_HP_X, DUNGEON_UI_HP_Y, fill_w, DUNGEON_UI_INT_2, DUNGEON_UI_HEX_HP_SHINE);
    }
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_HP, DUNGEON_UI_HP_X + DUNGEON_UI_INT_4, DUNGEON_UI_HP_Y + DUNGEON_UI_INT_3, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);
    uint32_t hp_val = (game->player.health > DUNGEON_UI_F32_ZERO) ? (uint32_t)game->player.health : DUNGEON_UI_U32_0;
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, hp_val, DUNGEON_UI_HP_X + DUNGEON_UI_INT_28, DUNGEON_UI_HP_Y + DUNGEON_UI_INT_3, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_SLASH, DUNGEON_UI_HP_X + DUNGEON_UI_INT_52, DUNGEON_UI_HP_Y + DUNGEON_UI_INT_3, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, (uint32_t)game->player.max_health, DUNGEON_UI_HP_X + DUNGEON_UI_INT_60, DUNGEON_UI_HP_Y + DUNGEON_UI_INT_3, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);

    ui_draw_coin_icon(pixels, screen_w, screen_h, DUNGEON_UI_GOLD_X, DUNGEON_UI_GOLD_Y);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_GOLD, DUNGEON_UI_GOLD_X + DUNGEON_UI_INT_14, DUNGEON_UI_GOLD_Y + DUNGEON_UI_INT_1, DUNGEON_UI_HEX_GOLD, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, game->inventory.gold, DUNGEON_UI_GOLD_X + DUNGEON_UI_INT_60, DUNGEON_UI_GOLD_Y + DUNGEON_UI_INT_1, DUNGEON_UI_HEX_GOLD_LIGHT, DUNGEON_UI_FONT_SCALE_1);

    ui_draw_card_frame(pixels, screen_w, screen_h, DUNGEON_UI_WEAPON_X, DUNGEON_UI_WEAPON_Y, DUNGEON_UI_WEAPON_W, DUNGEON_UI_WEAPON_H);
    uint32_t badge_col = ui_get_enchant_hex(game->inventory.weapon.enchantment);
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_8, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_8, DUNGEON_UI_BADGE_SIZE, DUNGEON_UI_BADGE_SIZE, badge_col);
    ui_stroke_rect(pixels, screen_w, screen_h, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_8, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_8, DUNGEON_UI_BADGE_SIZE, DUNGEON_UI_BADGE_SIZE, DUNGEON_UI_HEX_WHITE);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_WEAPON, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_30, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_8, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, get_weapon_tier_name(game->inventory.weapon.tier), DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_70, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_8, DUNGEON_UI_HEX_GOLD_LIGHT, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_DMG, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_30, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_20, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
    uint32_t dmg_val = (uint32_t)dungeon_weapon_get_total_damage(&game->inventory.weapon);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, dmg_val, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_70, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_20, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);

    if (dungeon_weapon_can_upgrade(&game->inventory.weapon, game->inventory.gold)) {
        dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_UPGRADE, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_8, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_36, DUNGEON_UI_HEX_GOLD, DUNGEON_UI_FONT_SCALE_1);
        uint32_t up_cost = dungeon_weapon_get_upgrade_cost(&game->inventory.weapon);
        dungeon_font_draw_uint32(pixels, screen_w, screen_h, up_cost, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_90, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_36, DUNGEON_UI_HEX_GOLD_LIGHT, DUNGEON_UI_FONT_SCALE_1);
        dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_ALTIN, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_110, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_36, DUNGEON_UI_HEX_GOLD, DUNGEON_UI_FONT_SCALE_1);
    } else if (game->inventory.weapon.tier >= DUNGEON_UI_U32_4) {
        dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_UPGRADE_MAX, DUNGEON_UI_WEAPON_X + DUNGEON_UI_INT_8, DUNGEON_UI_WEAPON_Y + DUNGEON_UI_INT_36, DUNGEON_UI_HEX_CYAN, DUNGEON_UI_FONT_SCALE_1);
    }

    uint32_t potion_count = DUNGEON_UI_U32_0;
    for (uint32_t i = DUNGEON_UI_U32_0; i < DUNGEON_INVENTORY_CAPACITY; i += DUNGEON_UI_U32_1) {
        if (game->inventory.slots[i] == (uint8_t)DUNGEON_ITEM_TYPE_POTION_HEALTH) {
            potion_count += DUNGEON_UI_U32_1;
        }
    }
    ui_draw_card_frame(pixels, screen_w, screen_h, DUNGEON_UI_POTION_X, DUNGEON_UI_POTION_Y, DUNGEON_UI_INT_140, DUNGEON_UI_INT_24);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_POTION, DUNGEON_UI_POTION_X + DUNGEON_UI_INT_6, DUNGEON_UI_POTION_Y + DUNGEON_UI_INT_8, DUNGEON_UI_HEX_CRIMSON, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, potion_count, DUNGEON_UI_POTION_X + DUNGEON_UI_INT_70, DUNGEON_UI_POTION_Y + DUNGEON_UI_INT_8, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_ADET, DUNGEON_UI_POTION_X + DUNGEON_UI_INT_86, DUNGEON_UI_POTION_Y + DUNGEON_UI_INT_8, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
}

void dungeon_ui_render_victory(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h, const DungeonGame *game, float elapsed_time)
{
    if (pixels == NULL || game == NULL || screen_w == DUNGEON_UI_U32_0 || screen_h == DUNGEON_UI_U32_0) {
        return;
    }
    static const uint32_t spark_colors[] = {
        DUNGEON_UI_HEX_PARTICLE_1, DUNGEON_UI_HEX_PARTICLE_2,
        DUNGEON_UI_HEX_PARTICLE_3, DUNGEON_UI_HEX_PARTICLE_4
    };
    uint32_t t_shift = (uint32_t)(elapsed_time * DUNGEON_UI_INT_40);
    for (uint32_t p = DUNGEON_UI_U32_0; p < DUNGEON_UI_PARTICLE_COUNT; p += DUNGEON_UI_U32_1) {
        int32_t px = (int32_t)((p * DUNGEON_UI_INT_28 + t_shift) % screen_w);
        int32_t py = (int32_t)((p * DUNGEON_UI_INT_44 + (t_shift * DUNGEON_UI_U32_2)) % screen_h);
        uint32_t c = spark_colors[p % DUNGEON_UI_U32_4];
        ui_fill_rect(pixels, screen_w, screen_h, px, py, DUNGEON_UI_INT_3, DUNGEON_UI_INT_3, c);
    }
    int32_t cx = ((int32_t)screen_w - DUNGEON_UI_VICTORY_W) / DUNGEON_UI_INT_2;
    int32_t cy = ((int32_t)screen_h - DUNGEON_UI_VICTORY_H) / DUNGEON_UI_INT_2;
    ui_draw_card_frame(pixels, screen_w, screen_h, cx, cy, DUNGEON_UI_VICTORY_W, DUNGEON_UI_VICTORY_H);

    int32_t bw = dungeon_font_string_width(DUNGEON_UI_STR_VICTORY, DUNGEON_UI_FONT_SCALE_2);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_VICTORY, cx + ((DUNGEON_UI_VICTORY_W - bw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_18, DUNGEON_UI_HEX_VICTORY_BANNER, DUNGEON_UI_FONT_SCALE_2);

    int32_t sw1 = dungeon_font_string_width(DUNGEON_UI_STR_VICTORY_SUB, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_VICTORY_SUB, cx + ((DUNGEON_UI_VICTORY_W - sw1) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_52, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);

    int32_t sw2 = dungeon_font_string_width(DUNGEON_UI_STR_VICTORY_CLEARED, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_VICTORY_CLEARED, cx + ((DUNGEON_UI_VICTORY_W - sw2) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_70, DUNGEON_UI_HEX_GOLD, DUNGEON_UI_FONT_SCALE_1);

    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_FINAL_GOLD, cx + DUNGEON_UI_INT_80, cy + DUNGEON_UI_INT_100, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, game->inventory.gold, cx + DUNGEON_UI_INT_180, cy + DUNGEON_UI_INT_100, DUNGEON_UI_HEX_GOLD_LIGHT, DUNGEON_UI_FONT_SCALE_1);

    uint32_t blink = (uint32_t)(elapsed_time * DUNGEON_UI_F32_FOUR) % DUNGEON_UI_U32_2;
    if (blink == DUNGEON_UI_U32_0) {
        int32_t pw = dungeon_font_string_width(DUNGEON_UI_STR_PROMPT_RESTART, DUNGEON_UI_FONT_SCALE_1);
        dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_PROMPT_RESTART, cx + ((DUNGEON_UI_VICTORY_W - pw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_140, DUNGEON_UI_HEX_CYAN, DUNGEON_UI_FONT_SCALE_1);
    }
    int32_t mw = dungeon_font_string_width(DUNGEON_UI_STR_PROMPT_MENU, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_PROMPT_MENU, cx + ((DUNGEON_UI_VICTORY_W - mw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_165, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
}

void dungeon_ui_render_game_over(uint32_t *pixels, uint32_t screen_w, uint32_t screen_h, const DungeonGame *game, float elapsed_time)
{
    if (pixels == NULL || game == NULL || screen_w == DUNGEON_UI_U32_0 || screen_h == DUNGEON_UI_U32_0) {
        return;
    }
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_INT_0, DUNGEON_UI_INT_0, (int32_t)screen_w, DUNGEON_UI_INT_20, DUNGEON_UI_HEX_BLOOD_TINT);
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_INT_0, (int32_t)screen_h - DUNGEON_UI_INT_20, (int32_t)screen_w, DUNGEON_UI_INT_20, DUNGEON_UI_HEX_BLOOD_TINT);
    ui_fill_rect(pixels, screen_w, screen_h, DUNGEON_UI_INT_0, DUNGEON_UI_INT_20, DUNGEON_UI_INT_20, (int32_t)screen_h - DUNGEON_UI_INT_40, DUNGEON_UI_HEX_BLOOD_TINT);
    ui_fill_rect(pixels, screen_w, screen_h, (int32_t)screen_w - DUNGEON_UI_INT_20, DUNGEON_UI_INT_20, DUNGEON_UI_INT_20, (int32_t)screen_h - DUNGEON_UI_INT_40, DUNGEON_UI_HEX_BLOOD_TINT);

    int32_t cx = ((int32_t)screen_w - DUNGEON_UI_GAMEOVER_W) / DUNGEON_UI_INT_2;
    int32_t cy = ((int32_t)screen_h - DUNGEON_UI_GAMEOVER_H) / DUNGEON_UI_INT_2;
    ui_draw_card_frame(pixels, screen_w, screen_h, cx, cy, DUNGEON_UI_GAMEOVER_W, DUNGEON_UI_GAMEOVER_H);

    int32_t bw = dungeon_font_string_width(DUNGEON_UI_STR_GAMEOVER, DUNGEON_UI_FONT_SCALE_2);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_GAMEOVER, cx + ((DUNGEON_UI_GAMEOVER_W - bw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_18, DUNGEON_UI_HEX_CRIMSON, DUNGEON_UI_FONT_SCALE_2);

    int32_t sw = dungeon_font_string_width(DUNGEON_UI_STR_GAMEOVER_SUB, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_GAMEOVER_SUB, cx + ((DUNGEON_UI_GAMEOVER_W - sw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_55, DUNGEON_UI_HEX_WHITE, DUNGEON_UI_FONT_SCALE_1);

    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_FINAL_GOLD, cx + DUNGEON_UI_INT_70, cy + DUNGEON_UI_INT_90, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_uint32(pixels, screen_w, screen_h, game->inventory.gold, cx + DUNGEON_UI_INT_170, cy + DUNGEON_UI_INT_90, DUNGEON_UI_HEX_GOLD_LIGHT, DUNGEON_UI_FONT_SCALE_1);

    uint32_t blink = (uint32_t)(elapsed_time * DUNGEON_UI_F32_FOUR) % DUNGEON_UI_U32_2;
    if (blink == DUNGEON_UI_U32_0) {
        int32_t pw = dungeon_font_string_width(DUNGEON_UI_STR_PROMPT_RETRY, DUNGEON_UI_FONT_SCALE_1);
        dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_PROMPT_RETRY, cx + ((DUNGEON_UI_GAMEOVER_W - pw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_130, DUNGEON_UI_HEX_GOLD, DUNGEON_UI_FONT_SCALE_1);
    }
    int32_t mw = dungeon_font_string_width(DUNGEON_UI_STR_PROMPT_MENU, DUNGEON_UI_FONT_SCALE_1);
    dungeon_font_draw_string(pixels, screen_w, screen_h, DUNGEON_UI_STR_PROMPT_MENU, cx + ((DUNGEON_UI_GAMEOVER_W - mw) / DUNGEON_UI_INT_2), cy + DUNGEON_UI_INT_155, DUNGEON_UI_HEX_GRAY, DUNGEON_UI_FONT_SCALE_1);
}
