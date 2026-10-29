#include "game/dungeon_save.h"
#include <string.h>

EngineResult dungeon_save_serialize(
    const DungeonSaveData *data,
    uint8_t *buffer,
    size_t capacity,
    size_t *out_written_bytes)
{
    if (data == NULL || buffer == NULL || out_written_bytes == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (capacity < sizeof(DungeonSaveData)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    DungeonSaveData copy = *data;
    copy.magic = DUNGEON_SAVE_MAGIC;
    copy.version = DUNGEON_SAVE_VERSION;

    memcpy(buffer, &copy, sizeof(DungeonSaveData));
    *out_written_bytes = sizeof(DungeonSaveData);
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_save_deserialize(
    const uint8_t *buffer,
    size_t size,
    DungeonSaveData *out_data)
{
    if (buffer == NULL || out_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (size < sizeof(DungeonSaveData)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    DungeonSaveData temp;
    memcpy(&temp, buffer, sizeof(DungeonSaveData));

    if (temp.magic != DUNGEON_SAVE_MAGIC) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (temp.version != DUNGEON_SAVE_VERSION) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_data = temp;
    return ENGINE_RESULT_OK;
}
