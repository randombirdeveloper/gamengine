#include "game/dungeon_weapon.h"
#include <string.h>
#include "game/dungeon_defs.h"

EngineResult dungeon_weapon_init(DungeonWeapon *weapon)
{
    if (weapon == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    weapon->tier = DUNGEON_WEAPON_TIER_DAGGER;
    weapon->level = DUNGEON_U32_ONE;
    weapon->enchantment = DUNGEON_ENCHANT_NONE;
    weapon->base_damage = DUNGEON_DAMAGE_DAGGER;
    weapon->reach = DUNGEON_REACH_DAGGER;
    return ENGINE_RESULT_OK;
}

StringView dungeon_weapon_get_tier_locale_key(uint32_t tier)
{
    switch (tier) {
    case DUNGEON_WEAPON_TIER_DAGGER:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_DAGGER);
    case DUNGEON_WEAPON_TIER_SWORD:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_SWORD);
    case DUNGEON_WEAPON_TIER_AXE:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_AXE);
    case DUNGEON_WEAPON_TIER_GREATSWORD:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_GREATSWORD);
    case DUNGEON_WEAPON_TIER_WARHAMMER:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_WARHAMMER);
    default:
        return string_view_from_cstr(DUNGEON_LOCALE_WEAPON_DAGGER);
    }
}

StringView dungeon_weapon_get_enchant_locale_key(uint32_t enchantment)
{
    switch (enchantment) {
    case DUNGEON_ENCHANT_FIRE:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_FIRE);
    case DUNGEON_ENCHANT_ICE:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_ICE);
    case DUNGEON_ENCHANT_LIGHTNING:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_LIGHTNING);
    case DUNGEON_ENCHANT_POISON:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_POISON);
    case DUNGEON_ENCHANT_VOID:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_VOID);
    case DUNGEON_ENCHANT_NONE:
    default:
        return string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_NONE);
    }
}

uint32_t dungeon_weapon_get_upgrade_cost(const DungeonWeapon *weapon)
{
    if (weapon == NULL) {
        return DUNGEON_UPGRADE_COST_MAX;
    }
    switch (weapon->tier) {
    case DUNGEON_WEAPON_TIER_DAGGER:
        return DUNGEON_UPGRADE_COST_SWORD;
    case DUNGEON_WEAPON_TIER_SWORD:
        return DUNGEON_UPGRADE_COST_AXE;
    case DUNGEON_WEAPON_TIER_AXE:
        return DUNGEON_UPGRADE_COST_GREATSWORD;
    case DUNGEON_WEAPON_TIER_GREATSWORD:
        return DUNGEON_UPGRADE_COST_WARHAMMER;
    default:
        return DUNGEON_UPGRADE_COST_MAX;
    }
}

bool dungeon_weapon_can_upgrade(const DungeonWeapon *weapon, uint32_t available_gold)
{
    if (weapon == NULL) {
        return false;
    }
    if (weapon->tier >= DUNGEON_WEAPON_TIER_WARHAMMER) {
        return false;
    }
    uint32_t cost = dungeon_weapon_get_upgrade_cost(weapon);
    return (available_gold >= cost);
}

EngineResult dungeon_weapon_upgrade(DungeonWeapon *weapon)
{
    if (weapon == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (weapon->tier >= DUNGEON_WEAPON_TIER_WARHAMMER) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    weapon->tier += DUNGEON_U32_ONE;
    weapon->level += DUNGEON_U32_ONE;
    switch (weapon->tier) {
    case DUNGEON_WEAPON_TIER_SWORD:
        weapon->base_damage = DUNGEON_DAMAGE_SWORD;
        weapon->reach = DUNGEON_REACH_SWORD;
        break;
    case DUNGEON_WEAPON_TIER_AXE:
        weapon->base_damage = DUNGEON_DAMAGE_AXE;
        weapon->reach = DUNGEON_REACH_AXE;
        break;
    case DUNGEON_WEAPON_TIER_GREATSWORD:
        weapon->base_damage = DUNGEON_DAMAGE_GREATSWORD;
        weapon->reach = DUNGEON_REACH_GREATSWORD;
        break;
    case DUNGEON_WEAPON_TIER_WARHAMMER:
        weapon->base_damage = DUNGEON_DAMAGE_WARHAMMER;
        weapon->reach = DUNGEON_REACH_WARHAMMER;
        break;
    default:
        break;
    }
    return ENGINE_RESULT_OK;
}

EngineResult dungeon_weapon_set_enchantment(DungeonWeapon *weapon, uint32_t enchantment)
{
    if (weapon == NULL || enchantment >= DUNGEON_ENCHANT_COUNT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    weapon->enchantment = enchantment;
    return ENGINE_RESULT_OK;
}

float dungeon_weapon_get_total_damage(const DungeonWeapon *weapon)
{
    if (weapon == NULL) {
        return DUNGEON_F32_ZERO;
    }
    float bonus = DUNGEON_ENCHANT_BONUS_NONE;
    switch (weapon->enchantment) {
    case DUNGEON_ENCHANT_FIRE:
        bonus = DUNGEON_ENCHANT_BONUS_FIRE;
        break;
    case DUNGEON_ENCHANT_ICE:
        bonus = DUNGEON_ENCHANT_BONUS_ICE;
        break;
    case DUNGEON_ENCHANT_LIGHTNING:
        bonus = DUNGEON_ENCHANT_BONUS_LIGHTNING;
        break;
    case DUNGEON_ENCHANT_POISON:
        bonus = DUNGEON_ENCHANT_BONUS_POISON;
        break;
    case DUNGEON_ENCHANT_VOID:
        bonus = DUNGEON_ENCHANT_BONUS_VOID;
        break;
    default:
        break;
    }
    return weapon->base_damage + bonus;
}

Vec4 dungeon_weapon_get_glow_color(const DungeonWeapon *weapon)
{
    if (weapon == NULL) {
        return vec4_create(DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO, DUNGEON_F32_ZERO);
    }
    switch (weapon->enchantment) {
    case DUNGEON_ENCHANT_FIRE:
        return vec4_create(DUNGEON_GLOW_FIRE_R, DUNGEON_GLOW_FIRE_G, DUNGEON_GLOW_FIRE_B, DUNGEON_GLOW_FIRE_A);
    case DUNGEON_ENCHANT_ICE:
        return vec4_create(DUNGEON_GLOW_ICE_R, DUNGEON_GLOW_ICE_G, DUNGEON_GLOW_ICE_B, DUNGEON_GLOW_ICE_A);
    case DUNGEON_ENCHANT_LIGHTNING:
        return vec4_create(DUNGEON_GLOW_LIGHTNING_R, DUNGEON_GLOW_LIGHTNING_G, DUNGEON_GLOW_LIGHTNING_B, DUNGEON_GLOW_LIGHTNING_A);
    case DUNGEON_ENCHANT_POISON:
        return vec4_create(DUNGEON_GLOW_POISON_R, DUNGEON_GLOW_POISON_G, DUNGEON_GLOW_POISON_B, DUNGEON_GLOW_POISON_A);
    case DUNGEON_ENCHANT_VOID:
        return vec4_create(DUNGEON_GLOW_VOID_R, DUNGEON_GLOW_VOID_G, DUNGEON_GLOW_VOID_B, DUNGEON_GLOW_VOID_A);
    case DUNGEON_ENCHANT_NONE:
    default:
        return vec4_create(DUNGEON_GLOW_NONE_R, DUNGEON_GLOW_NONE_G, DUNGEON_GLOW_NONE_B, DUNGEON_GLOW_NONE_A);
    }
}
