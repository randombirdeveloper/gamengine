#ifndef GAME_FPS_GAME_H
#define GAME_FPS_GAME_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_audio.h"
#include "game/fps_defs.h"
#include "game/fps_equipment.h"
#include "game/fps_hospital.h"
#include "game/fps_monster.h"
#include "game/fps_player.h"
#include "game/fps_weapon.h"
#include "memory/allocator.h"

typedef struct FpsGame {
    FpsPlayer player;
    FpsWeaponInventory weapons;
    FpsEquipment equipment;
    FpsHospital hospital;
    FpsHospital level_hospital;
    bool has_level_hospital;
    FpsMonster monsters[FPS_MONSTER_MAX_COUNT];
    uint32_t monster_count;
    uint32_t kill_count;
    uint32_t score;
    float elapsed_seconds;
    bool is_game_over;
    bool is_victory;
    bool is_paused;
    uint32_t queued_audio_events[FPS_AUDIO_EVENT_COUNT];
    size_t queued_audio_count;
    Allocator *allocator;
} FpsGame;

ENGINE_NODISCARD EngineResult fps_game_create(
    Allocator *allocator,
    FpsGame **out_game);

ENGINE_NODISCARD EngineResult fps_game_destroy(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_restart(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_spawn_monsters(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_update(
    FpsGame *game,
    float move_fwd,
    float move_str,
    float look_yaw,
    float look_pitch,
    bool sprint,
    bool jump,
    bool fire,
    bool reload,
    uint32_t switch_slot,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_game_poll_audio_events(
    FpsGame *game,
    uint32_t *out_events,
    size_t max_events,
    size_t *out_count);

#endif
