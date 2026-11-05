#ifndef GAME_DUNGEON_SAVE_H
#define GAME_DUNGEON_SAVE_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_save_defs.h"

typedef struct DungeonSaveData {
    uint32_t magic;
    uint32_t version;
    uint32_t floor;
    uint32_t gold;
    uint32_t weapon_tier;
    uint32_t enchantment;
    float player_health;
    float player_max_health;
} DungeonSaveData;

ENGINE_NODISCARD EngineResult dungeon_save_serialize(
    const DungeonSaveData *data,
    uint8_t *buffer,
    size_t capacity,
    size_t *out_written_bytes);

ENGINE_NODISCARD EngineResult dungeon_save_deserialize(
    const uint8_t *buffer,
    size_t size,
    DungeonSaveData *out_data);

#endif
