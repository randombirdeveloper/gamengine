#ifndef GAME_FPS_GAME_H
#define GAME_FPS_GAME_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_aim_tuning.h"
#include "game/fps_audio.h"
#include "game/fps_binoculars.h"
#include "game/fps_build_wall.h"
#include "game/fps_defs.h"
#include "game/fps_encounter.h"
#include "game/fps_energy.h"
#include "game/fps_game_input_types.h"
#include "game/fps_feedback_events.h"
#include "game/fps_equipment.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_state.h"
#include "game/fps_monster.h"
#include "game/fps_noise_field.h"
#include "game/fps_physical_carrying.h"
#include "game/fps_player.h"
#include "game/fps_progression.h"
#include "game/fps_room_light.h"
#include "game/fps_graffiti.h"
#include "game/fps_gurney_mobility.h"
#include "game/fps_scare_director.h"
#include "game/fps_weapon.h"
#include "game/fps_throwables.h"
#include "game/fps_weapon_pickups.h"
#include "memory/allocator.h"

typedef struct FpsGame {
    FpsMonsterAnimationTiming animation_timing;
    bool has_animation_timing;
    FpsPlayer player;
    FpsEnergyState energy;
    FpsGurneyMobility gurney_mobility;
    FpsBinoculars binoculars;
    FpsRoomLightManager room_lights;
    FpsWeaponInventory weapons;
    FpsEquipment equipment;
    FpsHospital hospital;
    FpsGraffitiManager graffiti;
    FpsScareDirector scare_director;
    FpsHospital level_hospital;
    bool has_level_hospital;
    FpsInteractionState interaction;
    FpsBuildWallManager build_walls;
    FpsThrowableWorld throwables;
    FpsWeaponPickupWorld weapon_pickups;
    FpsInteractionTuning interaction_tuning;
    bool has_interaction_tuning;
    FpsAimSettings aim_settings;
    bool has_aim_settings;
    FpsProgression progression;
    FpsEncounterDesc encounter_descs[FPS_HOSPITAL_ROOM_COUNT];
    FpsEncounterState encounters[FPS_HOSPITAL_ROOM_COUNT];
    FpsNoiseField noise_field;
    FpsPhysicalCarryingManager physical_carrying;
    FpsMonster monsters[FPS_MONSTER_MAX_COUNT];
    uint32_t monster_count;
    uint32_t next_monster_generation;
    uint32_t nav_query_cursor;
    uint32_t kill_count;
    uint32_t score;
    float elapsed_seconds;
    bool is_game_over;
    bool is_victory;
    bool is_paused;
    bool flashlight_enabled;
    bool minimap_hidden;
    uint64_t tick;
    uint32_t session_generation;
    uint64_t next_shot_id;
    uint64_t last_applied_shot_id;
    uint32_t last_applied_attack_id;
    uint32_t wave_spawned_mask;
    uint32_t current_wave;
    bool waves_enabled;
    Allocator *allocator;
} FpsGame;

ENGINE_NODISCARD EngineResult fps_game_create(
    Allocator *allocator,
    const FpsWeaponSettings *settings,
    FpsGame **out_game);

ENGINE_NODISCARD EngineResult fps_game_destroy(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_restart(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_spawn_monsters(
    FpsGame *game);

ENGINE_NODISCARD EngineResult fps_game_update(
    FpsGame *game,
    const FpsGameInput *input,
    float delta_time,
    FpsFeedbackWriter *feedback);

#endif
