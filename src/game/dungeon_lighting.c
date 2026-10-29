#include "game/dungeon_lighting.h"
#include <math.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_lighting_apply(
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    int32_t torch_screen_x,
    int32_t torch_screen_y,
    float inner_radius,
    float outer_radius,
    float ambient_level)
{
    if (pixels == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    float use_inner = (inner_radius <= DUNGEON_LIGHT_FALLOFF_MIN) ? DUNGEON_LIGHT_INNER_RADIUS : inner_radius;
    float use_outer = (outer_radius <= use_inner) ? DUNGEON_LIGHT_OUTER_RADIUS : outer_radius;
    float use_ambient = (ambient_level < DUNGEON_LIGHT_FALLOFF_MIN) ? DUNGEON_LIGHT_FALLOFF_MIN :
                        ((ambient_level > DUNGEON_LIGHT_FALLOFF_MAX) ? DUNGEON_LIGHT_FALLOFF_MAX : ambient_level);
    float radius_diff = use_outer - use_inner;

    for (uint32_t py = DUNGEON_U32_ZERO; py < height; ++py) {
        float dy = (float)((int32_t)py - torch_screen_y);
        float dy_sq = dy * dy;
        size_t row_start = (size_t)py * (size_t)width;

        for (uint32_t px = DUNGEON_U32_ZERO; px < width; ++px) {
            float dx = (float)((int32_t)px - torch_screen_x);
            float dist = sqrtf((dx * dx) + dy_sq);

            float brightness = DUNGEON_LIGHT_FALLOFF_MAX;
            if (dist > use_inner) {
                if (dist >= use_outer) {
                    brightness = use_ambient;
                } else {
                    float factor = DUNGEON_LIGHT_FALLOFF_MAX - ((dist - use_inner) / radius_diff);
                    brightness = use_ambient + (factor * (DUNGEON_LIGHT_FALLOFF_MAX - use_ambient));
                }
            }

            uint32_t pixel = pixels[row_start + (size_t)px];
            uint32_t a = pixel & DUNGEON_LIGHT_ALPHA_MASK;
            uint32_t r = (pixel >> DUNGEON_LIGHT_SHIFT_RED) & DUNGEON_LIGHT_CHANNEL_MASK;
            uint32_t g = (pixel >> DUNGEON_LIGHT_SHIFT_GREEN) & DUNGEON_LIGHT_CHANNEL_MASK;
            uint32_t b = (pixel >> DUNGEON_LIGHT_SHIFT_BLUE) & DUNGEON_LIGHT_CHANNEL_MASK;

            r = (uint32_t)((float)r * brightness);
            g = (uint32_t)((float)g * brightness);
            b = (uint32_t)((float)b * brightness);

            pixels[row_start + (size_t)px] = a |
                ((r & DUNGEON_LIGHT_CHANNEL_MASK) << DUNGEON_LIGHT_SHIFT_RED) |
                ((g & DUNGEON_LIGHT_CHANNEL_MASK) << DUNGEON_LIGHT_SHIFT_GREEN) |
                ((b & DUNGEON_LIGHT_CHANNEL_MASK) << DUNGEON_LIGHT_SHIFT_BLUE);
        }
    }
    return ENGINE_RESULT_OK;
}
