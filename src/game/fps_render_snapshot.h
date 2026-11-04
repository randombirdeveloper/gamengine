#ifndef GAME_FPS_RENDER_SNAPSHOT_H
#define GAME_FPS_RENDER_SNAPSHOT_H
#include "game/fps_game.h"
typedef struct FpsRenderMonster {
    uint32_t generation;
    uint32_t monster_kind;
    uint32_t role;
    Vec3 position;
    float yaw_degrees;
    uint32_t health;
    uint32_t max_health;
    bool is_active;
    FpsMonsterAnimController animation;
} FpsRenderMonster;
typedef struct FpsRenderSnapshot {
    FpsPlayer player;
    FpsWeaponInventory weapons;
    FpsHospital hospital;
    FpsInteractionFocus focus;
    FpsInteractionTooltip tooltip;
    Quat camera_orientation;
    float viewmodel_lower_weight;
    uint32_t gurney_phase;
    FpsRenderMonster monsters[FPS_MONSTER_MAX_COUNT];
    uint32_t monster_count;
    uint32_t kill_count;
    uint32_t score;
    float elapsed_seconds;
    bool is_game_over;
    bool is_victory;
    bool is_paused;
    uint64_t tick;
    uint32_t session_generation;
} FpsRenderSnapshot;
ENGINE_NODISCARD EngineResult fps_render_snapshot_capture(const FpsGame *game, FpsRenderSnapshot *out_snapshot);
#endif
