#ifndef GAME_FPS_SCENARIO_H
#define GAME_FPS_SCENARIO_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_game.h"
#include "game/fps_render_snapshot.h"
#include "game/fps_scenario_defs.h"
#include "memory/allocator.h"
#include "vfs/vfs_context.h"

typedef struct FpsGpuView FpsGpuView;

typedef struct FpsScenario {
    Vec4 pose;
    Vec4 target;
    Vec4 timing;
    Vec4 actions;
    uint32_t monster_kind;
    float look_pitch_degrees;
    bool training_target;
} FpsScenario;

typedef struct FpsScenarioResult {
    FpsRenderSnapshot snapshot;
    uint64_t event_hash;
    uint32_t event_count;
    uint32_t shot_count;
    uint32_t damage_count;
    uint32_t impact_count;
} FpsScenarioResult;

typedef struct FpsScenarioContext {
    FpsGame *game;
    FpsFeedbackStream *stream;
    FpsGpuView *gpu_view;
} FpsScenarioContext;

ENGINE_NODISCARD EngineResult fps_scenario_load(
    Allocator *allocator,
    VfsContext *vfs,
    uint32_t variant,
    FpsScenario *out_scenario);

ENGINE_NODISCARD EngineResult fps_scenario_validate(
    const FpsScenario *scenario);

ENGINE_NODISCARD EngineResult fps_scenario_run(
    const FpsScenarioContext *context,
    const FpsScenario *scenario,
    FpsScenarioResult *out_result);

#endif
