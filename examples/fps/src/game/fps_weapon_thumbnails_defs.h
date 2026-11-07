#ifndef GAME_FPS_WEAPON_THUMBNAILS_DEFS_H
#define GAME_FPS_WEAPON_THUMBNAILS_DEFS_H

#include "math/vec4.h"

#define FPS_THUMB_COLOR_STEEL ((Vec4){ 0.82f, 0.88f, 0.92f, 0.95f })
#define FPS_THUMB_COLOR_STEEL_DARK ((Vec4){ 0.42f, 0.48f, 0.54f, 0.90f })
#define FPS_THUMB_COLOR_WOOD ((Vec4){ 0.70f, 0.42f, 0.20f, 0.95f })
#define FPS_THUMB_COLOR_P90_MAG ((Vec4){ 0.95f, 0.74f, 0.22f, 0.95f })
#define FPS_THUMB_COLOR_SCOPE_GLASS ((Vec4){ 0.35f, 0.75f, 0.95f, 0.95f })
#define FPS_THUMB_COLOR_DARK_CUT ((Vec4){ 0.06f, 0.08f, 0.12f, 0.95f })
#define FPS_THUMB_COLOR_HIGHLIGHT ((Vec4){ 0.98f, 0.98f, 1.00f, 0.98f })

#define FPS_THUMB_U32_ZERO 0U
#define FPS_THUMB_U32_ONE 1U
#define FPS_THUMB_F32_ZERO 0.0f
#define FPS_THUMB_F32_HALF 0.5f
#define FPS_THUMB_F32_ONE 1.0f

#define FPS_THUMB_COLOR_SLOT_COL 0U
#define FPS_THUMB_COLOR_SLOT_AC 1U
#define FPS_THUMB_COLOR_SLOT_DARK 2U
#define FPS_THUMB_COLOR_SLOT_WOOD 3U
#define FPS_THUMB_COLOR_SLOT_MAG 4U
#define FPS_THUMB_COLOR_SLOT_GLASS 5U

typedef struct FpsThumbPart {
    float ox;
    float oy;
    float w;
    float h;
    uint32_t color_slot;
} FpsThumbPart;

#define FPS_THUMB_KNIFE_COUNT 6U
#define FPS_THUMB_KNIFE_PARTS { \
    {-18.0f, -2.0f, 22.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-16.0f,  1.0f, 20.0f, 2.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {  4.0f, -2.0f,  5.0f, 2.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-12.0f, -1.0f, 14.0f, 1.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-20.0f, -5.0f,  3.0f, 10.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-32.0f, -2.0f, 12.0f, 5.0f, FPS_THUMB_COLOR_SLOT_COL} \
}

#define FPS_THUMB_GLOCK_COUNT 7U
#define FPS_THUMB_GLOCK_PARTS { \
    {-14.0f, -6.0f, 28.0f, 6.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { 11.0f, -8.0f,  2.0f, 2.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-13.0f, -8.0f,  3.0f, 2.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    { -2.0f, -6.0f,  6.0f, 2.0f, FPS_THUMB_COLOR_SLOT_DARK}, \
    {-14.0f,  0.0f, 26.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -2.0f,  3.0f,  9.0f, 2.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-12.0f,  2.0f,  8.0f, 11.0f, FPS_THUMB_COLOR_SLOT_COL} \
}

#define FPS_THUMB_SHOTGUN_COUNT 7U
#define FPS_THUMB_SHOTGUN_PARTS { \
    {-18.0f, -4.0f, 38.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-14.0f, -1.0f, 30.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -6.0f, -6.0f, 18.0f, 2.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {  2.0f, -2.0f, 12.0f, 5.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-18.0f, -5.0f, 14.0f, 8.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-18.0f,  3.0f,  6.0f, 9.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-32.0f, -3.0f, 14.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL} \
}

#define FPS_THUMB_AK47_COUNT 8U
#define FPS_THUMB_AK47_PARTS { \
    { -8.0f, -2.0f, 34.0f, 2.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { 21.0f, -6.0f,  3.0f, 5.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    { -6.0f, -5.0f, 18.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -4.0f, -5.0f, 14.0f, 6.0f, FPS_THUMB_COLOR_SLOT_WOOD}, \
    {-20.0f, -4.0f, 15.0f, 7.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-10.0f,  3.0f,  6.0f, 9.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-20.0f,  3.0f,  5.0f, 8.0f, FPS_THUMB_COLOR_SLOT_WOOD}, \
    {-34.0f, -2.0f, 14.0f, 6.0f, FPS_THUMB_COLOR_SLOT_WOOD} \
}

#define FPS_THUMB_P90_COUNT 7U
#define FPS_THUMB_P90_PARTS { \
    {-22.0f, -2.0f, 36.0f, 10.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { 14.0f, -1.0f,  5.0f,  3.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    { -4.0f, -8.0f, 12.0f,  4.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -2.0f, -7.0f,  8.0f,  2.0f, FPS_THUMB_COLOR_SLOT_GLASS}, \
    {-18.0f, -4.0f, 22.0f,  3.0f, FPS_THUMB_COLOR_SLOT_MAG}, \
    {  4.0f,  1.0f,  5.0f,  5.0f, FPS_THUMB_COLOR_SLOT_DARK}, \
    { -8.0f,  2.0f,  6.0f,  5.0f, FPS_THUMB_COLOR_SLOT_DARK} \
}

#define FPS_THUMB_SNIPER_COUNT 8U
#define FPS_THUMB_SNIPER_PARTS { \
    {-10.0f,  -2.0f, 44.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { 34.0f,  -4.0f,  4.0f, 6.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    { 18.0f,   1.0f, 12.0f, 2.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-12.0f,  -7.0f, 20.0f, 3.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -3.0f, -10.0f,  3.0f, 3.0f, FPS_THUMB_COLOR_SLOT_AC}, \
    {-16.0f,  -3.0f, 16.0f, 6.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    { -6.0f,   3.0f,  6.0f, 5.0f, FPS_THUMB_COLOR_SLOT_COL}, \
    {-32.0f,  -2.0f, 16.0f, 6.0f, FPS_THUMB_COLOR_SLOT_COL} \
}

#endif
