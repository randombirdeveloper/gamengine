#ifndef GAME_DUNGEON_WEAPON_H
#define GAME_DUNGEON_WEAPON_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "core/string_view.h"
#include "math/vec4.h"

typedef struct DungeonWeapon {
    uint32_t tier;
    uint32_t level;
    uint32_t enchantment;
    float base_damage;
    float reach;
} DungeonWeapon;

ENGINE_NODISCARD EngineResult dungeon_weapon_init(
    DungeonWeapon *weapon);

ENGINE_NODISCARD StringView dungeon_weapon_get_tier_locale_key(
    uint32_t tier);

ENGINE_NODISCARD StringView dungeon_weapon_get_enchant_locale_key(
    uint32_t enchantment);

ENGINE_NODISCARD uint32_t dungeon_weapon_get_upgrade_cost(
    const DungeonWeapon *weapon);

ENGINE_NODISCARD bool dungeon_weapon_can_upgrade(
    const DungeonWeapon *weapon,
    uint32_t available_gold);

ENGINE_NODISCARD EngineResult dungeon_weapon_upgrade(
    DungeonWeapon *weapon);

ENGINE_NODISCARD EngineResult dungeon_weapon_set_enchantment(
    DungeonWeapon *weapon,
    uint32_t enchantment);

ENGINE_NODISCARD float dungeon_weapon_get_total_damage(
    const DungeonWeapon *weapon);

ENGINE_NODISCARD Vec4 dungeon_weapon_get_glow_color(
    const DungeonWeapon *weapon);

#endif
