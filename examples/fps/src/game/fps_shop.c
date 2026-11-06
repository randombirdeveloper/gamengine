#include "game/fps_shop.h"
#include "core/core_defs.h"
#include "game/fps_defs.h"

static const FpsShopEntry s_shop_catalog[FPS_SHOP_ITEM_COUNT] = {
    {FPS_SHOP_ITEM_GLOCK, FPS_SHOP_CAT_WEAPON, FPS_SHOP_PRICE_GLOCK, 17U, FPS_WEAPON_GLOCK, "Glock 17"},
    {FPS_SHOP_ITEM_SHOTGUN, FPS_SHOP_CAT_WEAPON, FPS_SHOP_PRICE_SHOTGUN, 8U, FPS_WEAPON_SHOTGUN, "Remington 870"},
    {FPS_SHOP_ITEM_AK47, FPS_SHOP_CAT_WEAPON, FPS_SHOP_PRICE_AK47, 30U, FPS_WEAPON_AK47, "AK-47"},
    {FPS_SHOP_ITEM_SNIPER, FPS_SHOP_CAT_WEAPON, FPS_SHOP_PRICE_SNIPER, 5U, FPS_WEAPON_SNIPER, "AWM Sniper"},
    {FPS_SHOP_ITEM_AMMO_PISTOL, FPS_SHOP_CAT_AMMO, FPS_SHOP_PRICE_AMMO_PISTOL, FPS_SHOP_AMMO_PISTOL_AMOUNT, FPS_WEAPON_GLOCK, "9mm Ammo Box"},
    {FPS_SHOP_ITEM_AMMO_SHOTGUN, FPS_SHOP_CAT_AMMO, FPS_SHOP_PRICE_AMMO_SHOTGUN, FPS_SHOP_AMMO_SHOTGUN_AMOUNT, FPS_WEAPON_SHOTGUN, "12G Shells Box"},
    {FPS_SHOP_ITEM_AMMO_RIFLE, FPS_SHOP_CAT_AMMO, FPS_SHOP_PRICE_AMMO_RIFLE, FPS_SHOP_AMMO_RIFLE_AMOUNT, FPS_WEAPON_AK47, "7.62mm Ammo Box"},
    {FPS_SHOP_ITEM_AMMO_SNIPER, FPS_SHOP_CAT_AMMO, FPS_SHOP_PRICE_AMMO_SNIPER, FPS_SHOP_AMMO_SNIPER_AMOUNT, FPS_WEAPON_SNIPER, ".338 Magnum Box"},
    {FPS_SHOP_ITEM_ARMOR_LIGHT, FPS_SHOP_CAT_ARMOR, FPS_SHOP_PRICE_ARMOR_LIGHT, FPS_SHOP_ARMOR_LIGHT_AMOUNT, FPS_WEAPON_COUNT, "Light Kevlar (+50)"},
    {FPS_SHOP_ITEM_ARMOR_HEAVY, FPS_SHOP_CAT_ARMOR, FPS_SHOP_PRICE_ARMOR_HEAVY, FPS_SHOP_ARMOR_HEAVY_AMOUNT, FPS_WEAPON_COUNT, "Assault Vest (+100)"},
    {FPS_SHOP_ITEM_MEDKIT, FPS_SHOP_CAT_MEDKIT, FPS_SHOP_PRICE_MEDKIT, FPS_SHOP_MEDKIT_AMOUNT, FPS_WEAPON_COUNT, "First Aid Medkit (+50)"},
    {FPS_SHOP_ITEM_GRENADE, FPS_SHOP_CAT_THROWABLE, FPS_SHOP_PRICE_GRENADE, FPS_SHOP_GRENADE_AMOUNT, FPS_THROWABLE_KIND_GRENADE, "M67 Frag Grenade"},
    {FPS_SHOP_ITEM_FLASH, FPS_SHOP_CAT_THROWABLE, FPS_SHOP_PRICE_FLASH, FPS_SHOP_FLASH_AMOUNT, FPS_THROWABLE_KIND_FLASH, "M84 Stun Grenade"},
    {FPS_SHOP_ITEM_SMOKE, FPS_SHOP_CAT_THROWABLE, FPS_SHOP_PRICE_SMOKE, FPS_SHOP_SMOKE_AMOUNT, FPS_THROWABLE_KIND_SMOKE, "M18 Smoke Grenade"}
};

const FpsShopEntry *fps_shop_get_entry(FpsShopItemId item_id)
{
    if ((uint32_t)item_id >= (uint32_t)FPS_SHOP_ITEM_COUNT) {
        return NULL;
    }
    return &s_shop_catalog[item_id];
}

bool fps_shop_can_purchase(
    const FpsPlayer *player,
    const FpsWeaponInventory *weapons,
    const FpsThrowableWorld *throwables,
    FpsShopItemId item_id)
{
    const FpsShopEntry *entry = fps_shop_get_entry(item_id);
    if (entry == NULL || player == NULL || weapons == NULL) {
        return false;
    }
    if (player->cash < entry->price) {
        return false;
    }
    if (entry->category == FPS_SHOP_CAT_WEAPON) {
        if (entry->weapon_type >= FPS_WEAPON_COUNT) {
            return false;
        }
        return !weapons->slots[entry->weapon_type].is_unlocked;
    }
    if (entry->category == FPS_SHOP_CAT_ARMOR) {
        return player->armor < player->max_armor;
    }
    if (entry->category == FPS_SHOP_CAT_MEDKIT) {
        return player->health < player->max_health;
    }
    if (entry->category == FPS_SHOP_CAT_THROWABLE) {
        if (throwables == NULL) { return false; }
        uint32_t max_cap = FPS_SHOP_MAX_GRENADES;
        if (entry->weapon_type == FPS_THROWABLE_KIND_FLASH) { max_cap = FPS_SHOP_MAX_FLASHES; }
        else if (entry->weapon_type == FPS_THROWABLE_KIND_SMOKE) { max_cap = FPS_SHOP_MAX_SMOKES; }
        return throwables->inventory[entry->weapon_type] < max_cap;
    }
    return true;
}

static void equip_purchased_weapon(FpsWeaponInventory *weapons, uint32_t wtype, uint32_t amount)
{
    weapons->slots[wtype].is_unlocked = true;
    weapons->slots[wtype].current_mag = amount;
    weapons->slots[wtype].reserve_ammo = amount * FPS_U32_TWO;
    if (weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] == FPS_WEAPON_COUNT) {
        weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] = wtype;
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_PRIMARY;
        weapons->active_slot = wtype;
    } else if (weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY] == FPS_WEAPON_COUNT) {
        weapons->loadout[FPS_LOADOUT_SLOT_SECONDARY] = wtype;
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_SECONDARY;
        weapons->active_slot = wtype;
    } else {
        weapons->loadout[FPS_LOADOUT_SLOT_PRIMARY] = wtype;
        weapons->active_loadout_slot = FPS_LOADOUT_SLOT_PRIMARY;
        weapons->active_slot = wtype;
    }
}

EngineResult fps_shop_purchase(
    FpsPlayer *player,
    FpsWeaponInventory *weapons,
    FpsThrowableWorld *throwables,
    FpsShopItemId item_id)
{
    if (player == NULL || weapons == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!fps_shop_can_purchase(player, weapons, throwables, item_id)) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    const FpsShopEntry *entry = fps_shop_get_entry(item_id);
    player->cash -= entry->price;

    if (entry->category == FPS_SHOP_CAT_WEAPON) {
        equip_purchased_weapon(weapons, entry->weapon_type, entry->amount);
    } else if (entry->category == FPS_SHOP_CAT_AMMO) {
        if (entry->weapon_type < FPS_WEAPON_COUNT) {
            weapons->slots[entry->weapon_type].reserve_ammo += entry->amount;
        }
    } else if (entry->category == FPS_SHOP_CAT_ARMOR) {
        uint32_t new_armor = player->armor + entry->amount;
        player->armor = new_armor > player->max_armor ? player->max_armor : new_armor;
    } else if (entry->category == FPS_SHOP_CAT_MEDKIT) {
        uint32_t new_hp = player->health + entry->amount;
        player->health = new_hp > player->max_health ? player->max_health : new_hp;
    } else if (entry->category == FPS_SHOP_CAT_THROWABLE) {
        if (throwables != NULL && entry->weapon_type < FPS_THROWABLE_TOTAL_KIND_COUNT) {
            throwables->inventory[entry->weapon_type] += entry->amount;
        }
    }
    return ENGINE_RESULT_OK;
}
