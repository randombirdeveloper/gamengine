#ifndef GAME_DUNGEON_ARMOR_H
#define GAME_DUNGEON_ARMOR_H

#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/dungeon_armor_defs.h"

typedef struct DungeonArmor {
    DungeonArmorType type;
    uint32_t defense;
    uint32_t durability;
} DungeonArmor;

ENGINE_NODISCARD EngineResult dungeon_armor_init(
    DungeonArmor *armor,
    DungeonArmorType type);

ENGINE_NODISCARD EngineResult dungeon_armor_mitigate(
    DungeonArmor *armor,
    uint32_t raw_damage,
    uint32_t *out_final_damage);

ENGINE_NODISCARD EngineResult dungeon_armor_get_name(
    DungeonArmorType type,
    const char **out_name);

ENGINE_NODISCARD uint32_t dungeon_armor_get_base_defense(
    DungeonArmorType type);

#endif
