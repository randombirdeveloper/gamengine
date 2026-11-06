#ifndef GAMEPLAY_GAME_SAVE_MANAGER_DEFS_H
#define GAMEPLAY_GAME_SAVE_MANAGER_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include "core/sha256_defs.h"
#include "math/quat.h"
#include "math/vec3.h"

#define GAME_SAVE_MAGIC 0x56415347u
#define GAME_SAVE_SCHEMA_VERSION 1u
#define GAME_SAVE_NAME_MAX 64u
#define GAME_SAVE_MAX_DESTROYED_OBJS 64u
#define GAME_SAVE_MAX_DEAD_ENEMIES 64u

#define GAME_SAVE_PRIMARY_PATH "@user://saves/slot_0.save"
#define GAME_SAVE_BACKUP_PATH "@user://saves/slot_0.bak"
#define GAME_SAVE_TEMP_PATH "@user://saves/slot_0.tmp"

#define GAME_SAVE_U32_ZERO 0u
#define GAME_SAVE_U32_ONE 1u
#define GAME_SAVE_SZ_ZERO ((size_t)0u)
#define GAME_SAVE_SZ_ONE ((size_t)1u)
#define GAME_SAVE_F32_ZERO 0.0f
#define GAME_SAVE_F32_ONE 1.0f

typedef enum GameSaveLoadStatus {
    GAME_SAVE_LOAD_OK = 0,
    GAME_SAVE_LOAD_FROM_BACKUP = 1,
    GAME_SAVE_LOAD_CORRUPT = 2,
    GAME_SAVE_LOAD_NOT_FOUND = 3
} GameSaveLoadStatus;

typedef struct GameSaveData {
    uint32_t magic;
    uint32_t schema_version;
    char game_version[GAME_SAVE_NAME_MAX];
    char module_version[GAME_SAVE_NAME_MAX];
    char scene_id[GAME_SAVE_NAME_MAX];
    char checkpoint_id[GAME_SAVE_NAME_MAX];
    float playtime_seconds;
    float player_health;
    float player_max_health;
    float player_stamina;
    float player_max_stamina;
    float player_posture;
    Vec3 player_position;
    Quat player_rotation;
    uint32_t primary_weapon_id;
    uint32_t secondary_weapon_id;
    uint32_t melee_weapon_id;
    uint32_t throwable_weapon_id;
    uint32_t ammo_primary;
    uint32_t ammo_secondary;
    uint32_t ammo_reserve_primary;
    uint32_t ammo_reserve_secondary;
    uint32_t grenade_count;
    uint32_t flashbang_count;
    uint32_t carried_object_id;
    bool carried_object_active;
    uint32_t objective_bitmask;
    uint32_t keycards_bitmask;
    uint32_t doors_unlocked_bitmask;
    uint32_t destroyed_obstacle_count;
    uint32_t destroyed_obstacles[GAME_SAVE_MAX_DESTROYED_OBJS];
    uint32_t dead_enemy_count;
    uint32_t dead_enemies[GAME_SAVE_MAX_DEAD_ENEMIES];
    uint8_t checksum[SHA256_DIGEST_SIZE_BYTES];
} GameSaveData;

#endif
