#ifndef GAME_FPS_SAVE_SLOTS_DEFS_H
#define GAME_FPS_SAVE_SLOTS_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/sha256_defs.h"
#include "math/vec3.h"
#include "game/fps_defs.h"
#include "game/fps_binoculars.h"
#include "game/fps_build_wall.h"
#include "game/fps_equipment.h"
#include "game/fps_monster.h"
#include "game/fps_objective.h"
#include "game/fps_throwables_defs.h"
#include "game/fps_tutorial.h"
#include "game/fps_weapon_pickups.h"

#define FPS_SAVE_SLOT_COUNT 3U
#define FPS_SAVE_SLOT_0 0U
#define FPS_SAVE_SLOT_1 1U
#define FPS_SAVE_SLOT_2 2U
#define FPS_SAVE_SLOT_INVALID 0xFFFFFFFFU
#define FPS_SAVE_SLOT_NAME_MAX 64U
#define FPS_SAVE_SLOT_ROOM_NAME_CAPACITY FPS_SAVE_SLOT_NAME_MAX
#define FPS_SAVE_MAGIC 0x53504648U
#define FPS_SAVE_VERSION_LEGACY 4U
#define FPS_SAVE_VERSION 5U

#define FPS_SAVE_URI_SLOT_0 "@user://saves/fps_slot_0.sav"
#define FPS_SAVE_URI_SLOT_1 "@user://saves/fps_slot_1.sav"
#define FPS_SAVE_URI_SLOT_2 "@user://saves/fps_slot_2.sav"
#define FPS_SAVE_BAK_SLOT_0 "@user://saves/fps_slot_0.bak"
#define FPS_SAVE_BAK_SLOT_1 "@user://saves/fps_slot_1.bak"
#define FPS_SAVE_BAK_SLOT_2 "@user://saves/fps_slot_2.bak"

#define FPS_SAVE_FMT_SUMMARY "%s | HP:%d | $%u"
#define FPS_SAVE_FMT_STR "%s"
#define FPS_SAVE_DEFAULT_LOC "HOSPITAL"
#define FPS_SAVE_EMPTY_LOC "EMPTY SLOT"

typedef struct FpsSaveSlotMeta {
    uint32_t slot_index;
    bool is_occupied;
    uint32_t playtime_seconds;
    int32_t player_hp;
    int32_t player_armor;
    uint32_t player_cash;
    uint32_t kill_count;
    uint32_t score;
    char location_name[FPS_SAVE_SLOT_NAME_MAX];
} FpsSaveSlotMeta;

typedef struct FpsSavedBuildWall {
    Vec3 position;
    float yaw_degrees;
    uint32_t health;
    uint32_t max_health;
    uint32_t crack_stage;
    uint32_t generation;
    bool is_active;
} FpsSavedBuildWall;

typedef struct FpsSavedBuildWalls {
    FpsSavedBuildWall walls[FPS_BUILD_WALL_CAPACITY];
    uint32_t active_count;
    uint32_t next_generation;
} FpsSavedBuildWalls;

typedef struct FpsSavedGurney {
    uint32_t persistent_id;
    uint32_t prop_index;
    Vec3 position;
    float yaw_degrees;
    uint32_t health;
    bool is_despawned;
} FpsSavedGurney;

typedef struct FpsSaveSlotPayload {
    uint32_t magic;
    uint32_t version;
    FpsSaveSlotMeta meta;
    Vec3 player_pos;
    float player_yaw;
    float player_pitch;
    uint32_t stance;
    uint32_t active_weapon_slot;
    uint32_t weapons_owned_mask;
    uint32_t weapon_mags[FPS_WEAPON_COUNT];
    uint32_t weapon_ammo[FPS_WEAPON_COUNT];
    uint32_t throwable_inventory[FPS_THROWABLE_TOTAL_KIND_COUNT];
    uint32_t doors_opened_mask;
    uint32_t room_lights_mask;
    uint32_t wave_spawned_mask;
    uint32_t active_room_index;
    bool flashlight_enabled;
    FpsEquipment equipment;
    FpsSavedBuildWalls build_walls;
    FpsWeaponPickupWorld weapon_pickups;
    FpsBinoculars binoculars;
    uint32_t monster_count;
    FpsMonster monsters[FPS_MONSTER_MAX_COUNT];
    FpsObjectiveManager objectives;
    FpsTutorialState tutorials;
    float energy_current;
    float energy_recovery_delay;
    bool energy_exhausted;
    uint32_t gurney_count;
    FpsSavedGurney gurneys[FPS_HOSPITAL_PROP_INSTANCE_CAPACITY];
    uint8_t sha256[SHA256_DIGEST_SIZE_BYTES];
} FpsSaveSlotPayload;

#endif
