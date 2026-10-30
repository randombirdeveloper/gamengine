#include "game/dungeon_armor.h"
#include <stddef.h>

static const char * const k_armor_names[DUNGEON_ARMOR_TYPE_COUNT] = {
    DUNGEON_ARMOR_NAME_NONE,
    DUNGEON_ARMOR_NAME_LEATHER,
    DUNGEON_ARMOR_NAME_CHAINMAIL,
    DUNGEON_ARMOR_NAME_IRON,
    DUNGEON_ARMOR_NAME_MYTHRIL,
    DUNGEON_ARMOR_NAME_DRAGON
};

uint32_t dungeon_armor_get_base_defense(DungeonArmorType type)
{
    switch (type) {
    case DUNGEON_ARMOR_LEATHER:
        return DUNGEON_ARMOR_LEATHER_DEFENSE;
    case DUNGEON_ARMOR_CHAINMAIL:
        return DUNGEON_ARMOR_CHAINMAIL_DEFENSE;
    case DUNGEON_ARMOR_IRON_PLATE:
        return DUNGEON_ARMOR_IRON_DEFENSE;
    case DUNGEON_ARMOR_MYTHRIL:
        return DUNGEON_ARMOR_MYTHRIL_DEFENSE;
    case DUNGEON_ARMOR_DRAGON_SCALE:
        return DUNGEON_ARMOR_DRAGON_DEFENSE;
    case DUNGEON_ARMOR_NONE:
    case DUNGEON_ARMOR_TYPE_COUNT:
    default:
        return DUNGEON_ARMOR_NONE_DEFENSE;
    }
}

EngineResult dungeon_armor_init(
    DungeonArmor *armor,
    DungeonArmorType type)
{
    if (armor == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    armor->type = type;
    armor->defense = dungeon_armor_get_base_defense(type);
    armor->durability = DUNGEON_ARMOR_DURABILITY_MAX;
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_armor_mitigate(
    DungeonArmor *armor,
    uint32_t raw_damage,
    uint32_t *out_final_damage)
{
    if (armor == NULL || out_final_damage == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (raw_damage <= armor->defense) {
        *out_final_damage = DUNGEON_ARMOR_MIN_DAMAGE;
    } else {
        *out_final_damage = raw_damage - armor->defense;
    }
    if (armor->durability > DUNGEON_ARMOR_ZERO_U32) {
        armor->durability -= DUNGEON_ARMOR_DEGRADE_STEP;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_armor_get_name(
    DungeonArmorType type,
    const char **out_name)
{
    if (out_name == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if ((uint32_t)type >= (uint32_t)DUNGEON_ARMOR_TYPE_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_name = k_armor_names[type];
    return ENGINE_RESULT_OK;
}
