#include "game/dungeon_slash.h"
#include <math.h>
#include <stddef.h>
#include "game/dungeon_defs.h"
#include "game/dungeon_sprite_defs.h"

static void slash_put_pixel(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t px,
    int32_t py,
    uint32_t color)
{
    if (px >= DUNGEON_SLASH_I0 && px < (int32_t)fb_w &&
        py >= DUNGEON_SLASH_I0 && py < (int32_t)fb_h) {
        pixels[((size_t)py * (size_t)fb_w) + (size_t)px] = color;
    }
}

static void slash_put_dot(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    int32_t px,
    int32_t py,
    uint32_t color)
{
    slash_put_pixel(pixels, fb_w, fb_h, px, py, color);
    slash_put_pixel(pixels, fb_w, fb_h, px + DUNGEON_SLASH_I1, py, color);
    slash_put_pixel(pixels, fb_w, fb_h, px, py + DUNGEON_SLASH_I1, color);
}

static void render_dagger_thrust(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    float origin_x,
    float origin_y,
    float dir_x,
    float dir_y,
    float reach,
    uint32_t color_tip,
    uint32_t color_trail)
{
    float perp_x = -dir_y;
    float perp_y = dir_x;
    for (uint32_t s = DUNGEON_SLASH_U0; s < DUNGEON_SLASH_THRUST_STEPS; s += DUNGEON_SLASH_U1) {
        float factor = (float)s / (float)DUNGEON_SLASH_THRUST_STEPS;
        float dist = factor * reach;
        uint32_t col = (factor > DUNGEON_F32_HALF) ? color_tip : color_trail;

        int32_t cx = (int32_t)(origin_x + (dir_x * dist));
        int32_t cy = (int32_t)(origin_y + (dir_y * dist));
        slash_put_dot(pixels, fb_w, fb_h, cx, cy, col);

        float side_dist = (DUNGEON_F32_ONE - factor) * DUNGEON_SLASH_OFFSET_SIDE * DUNGEON_F32_HALF;
        int32_t lx = (int32_t)(origin_x + (dir_x * dist) + (perp_x * side_dist));
        int32_t ly = (int32_t)(origin_y + (dir_y * dist) + (perp_y * side_dist));
        slash_put_pixel(pixels, fb_w, fb_h, lx, ly, col);

        int32_t rx = (int32_t)(origin_x + (dir_x * dist) - (perp_x * side_dist));
        int32_t ry = (int32_t)(origin_y + (dir_y * dist) - (perp_y * side_dist));
        slash_put_pixel(pixels, fb_w, fb_h, rx, ry, col);
    }
}

static void render_sword_arc(
    uint32_t *pixels,
    uint32_t fb_w,
    uint32_t fb_h,
    float center_x,
    float center_y,
    float base_angle,
    float arc_spread,
    float radius,
    bool reverse,
    uint32_t core_col,
    uint32_t trail_col)
{
    float start_angle = reverse ? (base_angle + (arc_spread * DUNGEON_F32_HALF)) : (base_angle - (arc_spread * DUNGEON_F32_HALF));
    float sweep = reverse ? -arc_spread : arc_spread;

    for (uint32_t i = DUNGEON_SLASH_U0; i <= DUNGEON_SLASH_SAMPLE_COUNT; i += DUNGEON_SLASH_U1) {
        float t = (float)i / (float)DUNGEON_SLASH_SAMPLE_COUNT;
        float angle = start_angle + (sweep * t);
        float px = center_x + (cosf(angle) * radius);
        float py = center_y + (sinf(angle) * radius);

        uint32_t col = (t > DUNGEON_F32_HALF) ? core_col : trail_col;
        slash_put_dot(pixels, fb_w, fb_h, (int32_t)px, (int32_t)py, col);

        float in_px = center_x + (cosf(angle) * (radius - (float)DUNGEON_SLASH_I2));
        float in_py = center_y + (sinf(angle) * (radius - (float)DUNGEON_SLASH_I2));
        slash_put_pixel(pixels, fb_w, fb_h, (int32_t)in_px, (int32_t)in_py, trail_col);
    }
}

EngineResult dungeon_slash_render(
    uint32_t *pixels,
    uint32_t fb_width,
    uint32_t fb_height,
    float player_x,
    float player_y,
    float cam_x,
    float cam_y,
    uint32_t facing_direction,
    uint32_t weapon_tier,
    uint32_t combo_step,
    float swing_timer,
    float swing_duration,
    uint32_t enchant_glow)
{
    if (pixels == NULL || fb_width == DUNGEON_SLASH_U0 || fb_height == DUNGEON_SLASH_U0) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (swing_timer <= DUNGEON_F32_ZERO || swing_duration <= DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_OK;
    }
    float sx = player_x - cam_x;
    float sy = player_y - cam_y;
    float dir_x = DUNGEON_F32_ZERO;
    float dir_y = DUNGEON_F32_ZERO;
    float base_angle = DUNGEON_F32_ZERO;

    if (facing_direction == DUNGEON_DIR_EAST) {
        dir_x = DUNGEON_F32_ONE;
        base_angle = DUNGEON_F32_ZERO;
    } else if (facing_direction == DUNGEON_DIR_WEST) {
        dir_x = -DUNGEON_F32_ONE;
        base_angle = DUNGEON_SLASH_PI_F32;
    } else if (facing_direction == DUNGEON_DIR_SOUTH) {
        dir_y = DUNGEON_F32_ONE;
        base_angle = DUNGEON_SLASH_PI_HALF;
    } else {
        dir_y = -DUNGEON_F32_ONE;
        base_angle = DUNGEON_SLASH_PI_THREE_HALVES;
    }

    if (weapon_tier == DUNGEON_WEAPON_TIER_DAGGER) {
        uint32_t tip_col = (enchant_glow != DUNGEON_PAL_TRANSPARENT) ? enchant_glow : DUNGEON_SLASH_COLOR_CORE;
        uint32_t trail_col = DUNGEON_SLASH_COLOR_DAGGER;
        float reach = DUNGEON_SLASH_ARC_RADIUS_DAGGER;
        render_dagger_thrust(pixels, fb_width, fb_height, sx, sy, dir_x, dir_y, reach, tip_col, trail_col);
    } else {
        bool is_finisher = (combo_step == DUNGEON_COMBO_STEP_FINISHER);
        bool is_combo_two = (combo_step == DUNGEON_COMBO_STEP_SECOND);
        float radius = is_finisher ? DUNGEON_SLASH_ARC_RADIUS_FINISHER : DUNGEON_SLASH_ARC_RADIUS_SWORD;
        float spread = is_finisher ? DUNGEON_SLASH_SPREAD_FINISHER : DUNGEON_SLASH_SPREAD_NORMAL;

        uint32_t core = is_finisher ? DUNGEON_SLASH_COLOR_FINISHER :
                        (enchant_glow != DUNGEON_PAL_TRANSPARENT) ? enchant_glow : DUNGEON_SLASH_COLOR_CORE;
        uint32_t trail = is_finisher ? DUNGEON_SLASH_COLOR_FINISHER_TRAIL : DUNGEON_SLASH_COLOR_SWORD_TRAIL;

        float arc_cx = sx + (dir_x * DUNGEON_SLASH_OFFSET_FORWARD);
        float arc_cy = sy + (dir_y * DUNGEON_SLASH_OFFSET_FORWARD);
        render_sword_arc(pixels, fb_width, fb_height, arc_cx, arc_cy, base_angle, spread, radius, is_combo_two, core, trail);
    }
    return ENGINE_RESULT_OK;
}