#ifndef EDITOR_EDITOR_ITEM_PALETTE_DEFS_H
#define EDITOR_EDITOR_ITEM_PALETTE_DEFS_H

#include <stddef.h>
#include <stdint.h>

#define ITEM_PALETTE_MAX_ENTRIES ((size_t)8U)
#define ITEM_PALETTE_NAME_MAX_LEN ((size_t)32U)
#define ITEM_PALETTE_DESC_MAX_LEN ((size_t)64U)
#define ITEM_PALETTE_TOTAL_PRESETS ((size_t)6U)

#define ITEM_PALETTE_ZERO_U32 ((uint32_t)0U)
#define ITEM_PALETTE_ONE_U32 ((uint32_t)1U)

#define ITEM_PAL_F_ZERO (0.0f)
#define ITEM_PAL_F_ONE (1.0f)
#define ITEM_PAL_F_NEG_ONE (-1.0f)
#define ITEM_PAL_F_TWO (2.0f)
#define ITEM_PAL_F_TEN (10.0f)

#define ITEM_NAME_PLAYER "Player"
#define ITEM_DESC_PLAYER "Controllable player hero entity"
#define ITEM_NAME_CAMERA "Camera"
#define ITEM_DESC_CAMERA "Viewport camera entity"
#define ITEM_NAME_LIGHT "Light"
#define ITEM_DESC_LIGHT "Point or directional light entity"
#define ITEM_NAME_FLOOR "DungeonFloor"
#define ITEM_DESC_FLOOR "Stone tile floor block"
#define ITEM_NAME_SPAWNER "EnemySpawner"
#define ITEM_DESC_SPAWNER "Enemy wave spawn emitter"
#define ITEM_NAME_PICKUP "ItemPickup"
#define ITEM_DESC_PICKUP "Collectible loot drop"

typedef enum EditorItemPresetType {
    ITEM_PRESET_PLAYER = 0,
    ITEM_PRESET_CAMERA = 1,
    ITEM_PRESET_LIGHT = 2,
    ITEM_PRESET_DUNGEON_FLOOR = 3,
    ITEM_PRESET_ENEMY_SPAWNER = 4,
    ITEM_PRESET_ITEM_PICKUP = 5
} EditorItemPresetType;

typedef struct EditorPaletteEntry {
    EditorItemPresetType preset_type;
    char name[ITEM_PALETTE_NAME_MAX_LEN];
    char description[ITEM_PALETTE_DESC_MAX_LEN];
} EditorPaletteEntry;

#endif
