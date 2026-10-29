#include "game/dungeon_shake.h"
#include <math.h>

EngineResult dungeon_shake_init(DungeonShake *shake)
{
    if (shake == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    shake->trauma = DUNGEON_SHAKE_TRAUMA_MIN;
    shake->time = DUNGEON_SHAKE_TRAUMA_MIN;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_shake_add_trauma(DungeonShake *shake, float amount)
{
    if (shake == NULL || amount < DUNGEON_SHAKE_TRAUMA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    shake->trauma += amount;
    if (shake->trauma > DUNGEON_SHAKE_TRAUMA_MAX) {
        shake->trauma = DUNGEON_SHAKE_TRAUMA_MAX;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_shake_update(DungeonShake *shake, float delta_seconds)
{
    if (shake == NULL || delta_seconds < DUNGEON_SHAKE_TRAUMA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    shake->time += delta_seconds;
    if (shake->trauma > DUNGEON_SHAKE_TRAUMA_MIN) {
        shake->trauma -= DUNGEON_SHAKE_DECAY_RATE * delta_seconds;
        if (shake->trauma < DUNGEON_SHAKE_TRAUMA_MIN) {
            shake->trauma = DUNGEON_SHAKE_TRAUMA_MIN;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_shake_get_offset(
    const DungeonShake *shake,
    float *out_offset_x,
    float *out_offset_y)
{
    if (shake == NULL || out_offset_x == NULL || out_offset_y == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (shake->trauma <= DUNGEON_SHAKE_TRAUMA_MIN) {
        *out_offset_x = DUNGEON_SHAKE_TRAUMA_MIN;
        *out_offset_y = DUNGEON_SHAKE_TRAUMA_MIN;
        return ENGINE_RESULT_OK;
    }
    float shake_power = shake->trauma * shake->trauma;
    *out_offset_x = sinf(shake->time * DUNGEON_SHAKE_FREQ_X) * DUNGEON_SHAKE_MAX_OFFSET_X * shake_power;
    *out_offset_y = cosf(shake->time * DUNGEON_SHAKE_FREQ_Y) * DUNGEON_SHAKE_MAX_OFFSET_Y * shake_power;
    return ENGINE_RESULT_OK;
}
