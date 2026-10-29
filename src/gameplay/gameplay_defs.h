#ifndef GAMEPLAY_DEFS_H
#define GAMEPLAY_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "math/vec3.h"

#define GAMEPLAY_NAME_MAX_BYTES ((size_t)32U)
#define GAMEPLAY_PATH_MAX_BYTES ((size_t)64U)
#define GAMEPLAY_INVENTORY_CAPACITY_MAX ((uint32_t)64U)
#define GAMEPLAY_MAX_STACK_SIZE ((uint32_t)99U)

#define GAMEPLAY_DEFAULT_WALK_SPEED ((float)4.0f)
#define GAMEPLAY_DEFAULT_SPRINT_SPEED ((float)8.5f)
#define GAMEPLAY_DEFAULT_ACCELERATION ((float)18.0f)
#define GAMEPLAY_DEFAULT_DECELERATION ((float)24.0f)
#define GAMEPLAY_DEFAULT_STAMINA_MAX ((float)100.0f)
#define GAMEPLAY_DEFAULT_STAMINA_DRAIN ((float)20.0f)
#define GAMEPLAY_DEFAULT_STAMINA_RECOVERY ((float)15.0f)
#define GAMEPLAY_DEFAULT_GRAVITY ((float)9.81f)

#define GAMEPLAY_U32_ZERO ((uint32_t)0U)
#define GAMEPLAY_U32_ONE ((uint32_t)1U)
#define GAMEPLAY_U32_INVALID ((uint32_t)0xFFFFFFFFU)

#define GAMEPLAY_SIZE_ZERO ((size_t)0U)
#define GAMEPLAY_SIZE_ONE ((size_t)1U)

#define GAMEPLAY_F32_ZERO ((float)0.0f)
#define GAMEPLAY_F32_ONE ((float)1.0f)
#define GAMEPLAY_F32_EPSILON ((float)0.0001f)

typedef enum CharacterMovementMode
{
    MOVEMENT_MODE_IDLE = 0,
    MOVEMENT_MODE_WALK = 1,
    MOVEMENT_MODE_SPRINT = 2,
    MOVEMENT_MODE_AIRBORNE = 3
} CharacterMovementMode;

typedef enum ItemCategory
{
    ITEM_CAT_WEAPON = 0,
    ITEM_CAT_ARMOR = 1,
    ITEM_CAT_CONSUMABLE = 2,
    ITEM_CAT_KEY = 3,
    ITEM_CAT_MATERIAL = 4
} ItemCategory;

typedef enum ItemRarity
{
    ITEM_RARITY_COMMON = 0,
    ITEM_RARITY_UNCOMMON = 1,
    ITEM_RARITY_RARE = 2,
    ITEM_RARITY_EPIC = 3,
    ITEM_RARITY_LEGENDARY = 4
} ItemRarity;

typedef struct CharacterControllerConfig
{
    float walk_speed;
    float sprint_speed;
    float acceleration;
    float deceleration;
    float max_stamina;
    float stamina_drain;
    float stamina_recovery;
    float gravity;
} CharacterControllerConfig;

typedef struct CharacterControllerState
{
    Vec3 position;
    Vec3 velocity;
    float current_speed;
    float stamina;
    CharacterMovementMode mode;
    bool is_sprinting;
    bool is_grounded;
} CharacterControllerState;

typedef struct InventoryItem
{
    uint32_t id;
    char name[GAMEPLAY_NAME_MAX_BYTES];
    ItemCategory category;
    ItemRarity rarity;
    uint32_t count;
    uint32_t max_stack;
    float weight;
    char icon_path[GAMEPLAY_PATH_MAX_BYTES];
} InventoryItem;

typedef struct InventorySlot
{
    InventoryItem item;
    bool is_occupied;
} InventorySlot;

#endif
