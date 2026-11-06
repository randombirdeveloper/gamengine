#ifndef GAME_FPS_SHOP_H
#define GAME_FPS_SHOP_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_player.h"
#include "game/fps_shop_defs.h"
#include "game/fps_throwables.h"
#include "game/fps_weapon.h"

typedef struct FpsShopEntry {
    FpsShopItemId id;
    FpsShopCategory category;
    uint32_t price;
    uint32_t amount;
    uint32_t weapon_type;
    const char *name;
} FpsShopEntry;

ENGINE_NODISCARD const FpsShopEntry *fps_shop_get_entry(
    FpsShopItemId item_id);

ENGINE_NODISCARD bool fps_shop_can_purchase(
    const FpsPlayer *player,
    const FpsWeaponInventory *weapons,
    const FpsThrowableWorld *throwables,
    FpsShopItemId item_id);

ENGINE_NODISCARD EngineResult fps_shop_purchase(
    FpsPlayer *player,
    FpsWeaponInventory *weapons,
    FpsThrowableWorld *throwables,
    FpsShopItemId item_id);

#endif
