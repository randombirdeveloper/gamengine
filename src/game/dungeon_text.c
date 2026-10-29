#include "game/dungeon_text.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_font.h"

EngineResult dungeon_text_init(DungeonFloatingTextPool *pool)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_FLOATING_TEXTS; ++i) {
        pool->texts[i].x = DUNGEON_F32_ZERO;
        pool->texts[i].y = DUNGEON_F32_ZERO;
        pool->texts[i].value = DUNGEON_U32_ZERO;
        pool->texts[i].color = DUNGEON_U32_ZERO;
        pool->texts[i].life = DUNGEON_F32_ZERO;
        pool->texts[i].max_life = DUNGEON_F32_ZERO;
        pool->texts[i].is_alive = false;
    }
    pool->next_index = DUNGEON_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_text_spawn(
    DungeonFloatingTextPool *pool,
    float world_x,
    float world_y,
    uint32_t value,
    uint32_t color)
{
    if (pool == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t slot = pool->next_index;
    pool->next_index = (pool->next_index + DUNGEON_U32_ONE) % DUNGEON_MAX_FLOATING_TEXTS;

    pool->texts[slot].x = world_x;
    pool->texts[slot].y = world_y;
    pool->texts[slot].value = value;
    pool->texts[slot].color = color;
    pool->texts[slot].life = DUNGEON_TEXT_LIFETIME_DEFAULT;
    pool->texts[slot].max_life = DUNGEON_TEXT_LIFETIME_DEFAULT;
    pool->texts[slot].is_alive = true;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_text_update(DungeonFloatingTextPool *pool, float delta_seconds)
{
    if (pool == NULL || delta_seconds < DUNGEON_F32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_FLOATING_TEXTS; ++i) {
        if (!pool->texts[i].is_alive) {
            continue;
        }
        pool->texts[i].life -= delta_seconds;
        if (pool->texts[i].life <= DUNGEON_F32_ZERO) {
            pool->texts[i].is_alive = false;
            continue;
        }
        pool->texts[i].y += DUNGEON_TEXT_FLOAT_SPEED_Y * delta_seconds;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_text_render(
    const DungeonFloatingTextPool *pool,
    uint32_t *pixels,
    uint32_t width,
    uint32_t height,
    float cam_x,
    float cam_y)
{
    if (pool == NULL || pixels == NULL || width == DUNGEON_U32_ZERO || height == DUNGEON_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_FLOATING_TEXTS; ++i) {
        if (!pool->texts[i].is_alive) {
            continue;
        }
        int32_t sx = (int32_t)(pool->texts[i].x - cam_x);
        int32_t sy = (int32_t)(pool->texts[i].y - cam_y);
        if (sx < -DUNGEON_TEXT_CHAR_SPACE || sx >= (int32_t)width ||
            sy < -DUNGEON_TEXT_CHAR_SPACE || sy >= (int32_t)height) {
            continue;
        }
        dungeon_font_draw_uint32(pixels, width, height, pool->texts[i].value, sx, sy, pool->texts[i].color, DUNGEON_TEXT_FONT_SCALE);
    }
    return ENGINE_RESULT_OK;
}

uint32_t dungeon_text_get_alive_count(const DungeonFloatingTextPool *pool)
{
    if (pool == NULL) {
        return DUNGEON_U32_ZERO;
    }
    uint32_t count = DUNGEON_U32_ZERO;
    for (uint32_t i = DUNGEON_U32_ZERO; i < DUNGEON_MAX_FLOATING_TEXTS; ++i) {
        if (pool->texts[i].is_alive) {
            count += DUNGEON_U32_ONE;
        }
    }
    return count;
}
