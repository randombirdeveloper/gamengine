#include "game/dungeon_sprite.h"
#include "game/dungeon_defs.h"

static void sprite_rect(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
    int32_t x0 = (x < DUNGEON_SPRITE_I0) ? DUNGEON_SPRITE_I0 : x;
    int32_t y0 = (y < DUNGEON_SPRITE_I0) ? DUNGEON_SPRITE_I0 : y;
    int32_t x1 = (x + w > (int32_t)fb_w) ? (int32_t)fb_w : (x + w);
    int32_t y1 = (y + h > (int32_t)fb_h) ? (int32_t)fb_h : (y + h);
    for (int32_t py = y0; py < y1; py += DUNGEON_SPRITE_I1) {
        size_t row = (size_t)py * (size_t)fb_w;
        for (int32_t px = x0; px < x1; px += DUNGEON_SPRITE_I1) {
            pixels[row + (size_t)px] = color;
        }
    }
}

static void sprite_block(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, int32_t px, int32_t py, int32_t pw, int32_t ph, bool flip_x, int32_t spr_w, uint32_t color)
{
    int32_t mx = flip_x ? (spr_w - px - pw) : px;
    sprite_rect(pixels, fb_w, fb_h, bx + (mx * DUNGEON_SPRITE_I2), by + (py * DUNGEON_SPRITE_I2), pw * DUNGEON_SPRITE_I2, ph * DUNGEON_SPRITE_I2, color);
}

static void draw_knight_weapon(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, int32_t bob, uint32_t frame, bool flip_x, uint32_t glow, uint32_t weapon_tier, uint32_t combo_step)
{
    uint32_t sw_col = (glow != DUNGEON_PAL_TRANSPARENT) ? glow : DUNGEON_PAL_KNIGHT_SWORD;
    if (weapon_tier == DUNGEON_WEAPON_TIER_DAGGER) {
        if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_DAGGER_BLADE);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I10, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_DAGGER_HILT);
        } else {
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I7 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_DAGGER_BLADE);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I11 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_DAGGER_HILT);
        }
    } else if (weapon_tier == DUNGEON_WEAPON_TIER_AXE) {
        if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_AXE_HEAD);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I6, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_AXE_WOOD);
        } else {
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I13, DUNGEON_SPRITE_I3 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_AXE_HEAD);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I13, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I6, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_AXE_WOOD);
        }
    } else {
        if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
            int32_t sw_y = (combo_step == DUNGEON_SPRITE_U2) ? DUNGEON_SPRITE_I4 : (combo_step == DUNGEON_SPRITE_U1) ? DUNGEON_SPRITE_I8 : DUNGEON_SPRITE_I6;
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, sw_y, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, sw_col);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I13, sw_y - DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I6, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_GOLD);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I14, sw_y - DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_SLASH);
        } else {
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I7, flip_x, DUNGEON_SPRITE_SIZE_16, sw_col);
            sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I9 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_GOLD);
        }
    }
}

void dungeon_sprite_draw_knight(uint32_t *pixels, uint32_t fb_width, uint32_t fb_height, int32_t center_x, int32_t center_y, uint32_t frame, bool flip_x, uint32_t enchant_glow, uint32_t weapon_tier, uint32_t combo_step)
{
    if (pixels == NULL || fb_width == DUNGEON_SPRITE_U0 || fb_height == DUNGEON_SPRITE_U0) {
        return;
    }
    int32_t bx = center_x - DUNGEON_SPRITE_SIZE_16;
    int32_t by = center_y - DUNGEON_SPRITE_SIZE_16;
    int32_t bob = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_l = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? -DUNGEON_SPRITE_I1 : (frame == DUNGEON_SPRITE_FRAME_WALK_2) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_r = -leg_l;

    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I7, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_CAPE_DARK);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I6, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_CAPE);

    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I0 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_PLUME);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I1 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_CREST);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I2 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_HELM);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_VISOR);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I9, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_WHITE);

    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_STEEL);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I10, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_STEEL);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_ARMOR);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_HIGHLIGHT);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I9 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_GOLD);

    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I7 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_SHIELD_BORDER);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I8 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_SHIELD_BLUE);

    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I11 + leg_l, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_SHADOW);
    sprite_block(pixels, fb_width, fb_height, bx, by, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I11 + leg_r, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_KNIGHT_SHADOW);

    draw_knight_weapon(pixels, fb_width, fb_height, bx, by, bob, frame, flip_x, enchant_glow, weapon_tier, combo_step);
}

static void draw_knight(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, uint32_t frame, bool flip_x, uint32_t glow)
{
    dungeon_sprite_draw_knight(pixels, fb_w, fb_h, bx + DUNGEON_SPRITE_SIZE_16, by + DUNGEON_SPRITE_SIZE_16, frame, flip_x, glow, DUNGEON_WEAPON_TIER_SWORD, DUNGEON_SPRITE_U0);
}

static void draw_goblin(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, uint32_t frame, bool flip_x)
{
    int32_t bob = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_l = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? -DUNGEON_SPRITE_I1 : (frame == DUNGEON_SPRITE_FRAME_WALK_2) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_r = -leg_l;

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I3 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_SKIN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_EAR_SHADOW);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I3 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_SKIN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_EAR_SHADOW);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I3 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_SKIN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_EYE);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I9, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I1, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_PUPIL);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I7 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_CLOTH);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I10 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I1, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_DARK);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I11 + leg_l, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_DARK);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I9, DUNGEON_SPRITE_I11 + leg_r, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_DARK);

    if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I10, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_DAGGER);
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I14, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_WHITE);
    } else {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I7 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_16, DUNGEON_PAL_GOBLIN_DAGGER);
    }
}

static void draw_troll(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, uint32_t frame, bool flip_x)
{
    int32_t bob = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_l = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? -DUNGEON_SPRITE_I1 : (frame == DUNGEON_SPRITE_FRAME_WALK_2) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_r = -leg_l;

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I3 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_SKIN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_TUSK);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I6 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_TUSK);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_EYE);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_EYE);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I8 + bob, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I6, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_DARK);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I8 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_MOSS);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I9 + bob, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_MOSS);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I14 + leg_l, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_SKIN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I11, DUNGEON_SPRITE_I14 + leg_r, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_SKIN);

    if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I14, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_SPIKE);
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I13, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I3, DUNGEON_SPRITE_I8, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_CLUB);
    } else {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I15, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_SPIKE);
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I16, DUNGEON_SPRITE_I7 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I8, flip_x, DUNGEON_SPRITE_SIZE_20, DUNGEON_PAL_TROLL_CLUB);
    }
}

static void draw_dragon(uint32_t *pixels, uint32_t fb_w, uint32_t fb_h, int32_t bx, int32_t by, uint32_t frame, bool flip_x)
{
    int32_t bob = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_l = (frame == DUNGEON_SPRITE_FRAME_WALK_1) ? -DUNGEON_SPRITE_I1 : (frame == DUNGEON_SPRITE_FRAME_WALK_2) ? DUNGEON_SPRITE_I1 : DUNGEON_SPRITE_I0;
    int32_t leg_r = -leg_l;

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I14, DUNGEON_SPRITE_I2 + bob, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_HORN);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I16, DUNGEON_SPRITE_I4 + bob, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_SCALE);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I20, DUNGEON_SPRITE_I5 + bob, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I2, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_EYE);

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I9 + bob, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I8, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_SCALE);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I12, DUNGEON_SPRITE_I12 + bob, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_BELLY);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I14 + bob, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_DARK);

    if (frame == DUNGEON_SPRITE_FRAME_WALK_1) {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I9, DUNGEON_SPRITE_I7, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_WING);
    } else {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I7, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I8, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_WING);
    }

    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I9, DUNGEON_SPRITE_I17 + leg_l, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_DARK);
    sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I15, DUNGEON_SPRITE_I17 + leg_r, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_DARK);

    if (frame == DUNGEON_SPRITE_FRAME_ATTACK) {
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I23, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I4, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_FIRE_RED);
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I24, DUNGEON_SPRITE_I5, DUNGEON_SPRITE_I4, DUNGEON_SPRITE_I5, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_FIRE_ORANGE);
        sprite_block(pixels, fb_w, fb_h, bx, by, DUNGEON_SPRITE_I25, DUNGEON_SPRITE_I6, DUNGEON_SPRITE_I2, DUNGEON_SPRITE_I3, flip_x, DUNGEON_SPRITE_SIZE_28, DUNGEON_PAL_DRAGON_FIRE_CORE);
    }
}

uint32_t dungeon_sprite_compute_frame(float anim_timer, bool is_moving, bool is_attacking)
{
    if (is_attacking) {
        return DUNGEON_SPRITE_FRAME_ATTACK;
    }
    if (is_moving) {
        uint32_t step = (uint32_t)(anim_timer * DUNGEON_SPRITE_ANIM_SPEED) % DUNGEON_SPRITE_ANIM_CYCLE_MOD;
        return (step == DUNGEON_SPRITE_U0) ? DUNGEON_SPRITE_FRAME_WALK_1 : DUNGEON_SPRITE_FRAME_WALK_2;
    }
    return DUNGEON_SPRITE_FRAME_IDLE;
}

void dungeon_sprite_draw(uint32_t *pixels, uint32_t fb_width, uint32_t fb_height, uint32_t sprite_type, int32_t center_x, int32_t center_y, uint32_t frame, bool flip_x, uint32_t enchant_glow)
{
    if (pixels == NULL || fb_width == DUNGEON_SPRITE_U0 || fb_height == DUNGEON_SPRITE_U0) {
        return;
    }
    int32_t size = DUNGEON_SPRITE_SIZE_16;
    if (sprite_type == DUNGEON_SPRITE_TYPE_TROLL) {
        size = DUNGEON_SPRITE_SIZE_20;
    } else if (sprite_type == DUNGEON_SPRITE_TYPE_DRAGON) {
        size = DUNGEON_SPRITE_SIZE_28;
    }
    int32_t bx = center_x - (size * DUNGEON_SPRITE_I2 / DUNGEON_SPRITE_I2);
    int32_t by = center_y - (size * DUNGEON_SPRITE_I2 / DUNGEON_SPRITE_I2);

    if (sprite_type == DUNGEON_SPRITE_TYPE_KNIGHT) {
        draw_knight(pixels, fb_width, fb_height, bx, by, frame, flip_x, enchant_glow);
    } else if (sprite_type == DUNGEON_SPRITE_TYPE_GOBLIN) {
        draw_goblin(pixels, fb_width, fb_height, bx, by, frame, flip_x);
    } else if (sprite_type == DUNGEON_SPRITE_TYPE_TROLL) {
        draw_troll(pixels, fb_width, fb_height, bx, by, frame, flip_x);
    } else if (sprite_type == DUNGEON_SPRITE_TYPE_DRAGON) {
        draw_dragon(pixels, fb_width, fb_height, bx, by, frame, flip_x);
    }
}