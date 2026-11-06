#ifndef GAME_FPS_SAVE_SLOTS_DEFS_H
#define GAME_FPS_SAVE_SLOTS_DEFS_H

#include <stdbool.h>
#include <stdint.h>
#include "core/sha256_defs.h"
#include "math/vec3.h"
#include "game/fps_defs.h"

#define FPS_SAVE_SLOT_COUNT 3U
#define FPS_SAVE_SLOT_0 0U
#define FPS_SAVE_SLOT_1 1U
#define FPS_SAVE_SLOT_2 2U
#define FPS_SAVE_SLOT_INVALID 0xFFFFFFFFU
#define FPS_SAVE_SLOT_NAME_MAX 64U
#define FPS_SAVE_MAGIC 0x53504648U
#define FPS_SAVE_VERSION 1U

#define FPS_SAVE_URI_SLOT_0 "@user://saves/fps_slot_0.sav"
#define FPS_SAVE_URI_SLOT_1 "@user://saves/fps_slot_1.sav"
#define FPS_SAVE_URI_SLOT_2 "@user://saves/fps_slot_2.sav"
#define FPS_SAVE_BAK_SLOT_0 "@user://saves/fps_slot_0.bak"
#define FPS_SAVE_BAK_SLOT_1 "@user://saves/fps_slot_1.bak"
#define FPS_SAVE_BAK_SLOT_2 "@user://saves/fps_slot_2.bak"

#define FPS_SAVE_FMT_SUMMARY "%s | HP:%d | $%u"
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
    uint32_t bandages;
    uint32_t grenades;
    uint32_t flashbangs;
    uint32_t doors_opened_mask;
    uint32_t room_lights_mask;
    uint8_t sha256[SHA256_DIGEST_SIZE_BYTES];
} FpsSaveSlotPayload;

#endif
