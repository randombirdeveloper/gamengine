#ifndef GAME_FPS_HUD_MODEL_H
#define GAME_FPS_HUD_MODEL_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_hud_model_defs.h"
#include "game/fps_render_snapshot.h"
#include "math/mat4.h"

typedef struct FpsHudEnemyBar {
    uint32_t monster_index;
    uint32_t role;
    uint32_t health;
    uint32_t max_health;
    float screen_x;
    float screen_y;
    float bar_width;
    float bar_height;
    float fill_width;
    float trail_width;
    uint32_t fill_color;
    bool is_visible;
} FpsHudEnemyBar;

typedef struct FpsHudModel {
    bool crosshair_hit_marker;
    float hit_marker_timer;
    uint32_t recent_damage_number;
    uint32_t enemy_bar_count;
    FpsHudEnemyBar enemy_bars[FPS_HUD_MODEL_MAX_BARS];
    float monster_trail_ratio[FPS_MONSTER_MAX_COUNT];
    FpsInteractionTooltip tooltip;
} FpsHudModel;

typedef struct FpsHudModelRequest {
    const FpsRenderSnapshot *snapshot;
    Mat4 view_projection;
    uint32_t screen_width;
    uint32_t screen_height;
    float delta_time;
} FpsHudModelRequest;

ENGINE_NODISCARD EngineResult fps_hud_model_init(
    FpsHudModel *model);

ENGINE_NODISCARD EngineResult fps_hud_model_feed_damage(
    FpsHudModel *model,
    uint32_t damage);

ENGINE_NODISCARD EngineResult fps_hud_model_update_timers(
    FpsHudModel *model,
    float delta_time);

ENGINE_NODISCARD EngineResult fps_hud_model_build(
    const FpsHudModelRequest *request,
    FpsHudModel *out_model);

#endif