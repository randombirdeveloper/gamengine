#ifndef GAME_FPS_SCENARIO_H
#define GAME_FPS_SCENARIO_H
#include "game/fps_render_snapshot.h"
#include "game/fps_scenario_defs.h"
typedef struct FpsScenario {
    Vec4 pose;
    Vec4 target;
    Vec4 timing;
    Vec4 actions;
} FpsScenario;
typedef struct FpsScenarioResult {
    FpsRenderSnapshot snapshot;
    uint64_t event_hash;
    uint32_t event_count;
} FpsScenarioResult;
ENGINE_NODISCARD EngineResult fps_scenario_load(Allocator *allocator, VfsContext *vfs, uint32_t variant, FpsScenario *out_scenario);
ENGINE_NODISCARD EngineResult fps_scenario_validate(const FpsScenario *scenario);
ENGINE_NODISCARD EngineResult fps_scenario_run(FpsGame *game, FpsFeedbackStream *stream, const FpsScenario *scenario, FpsScenarioResult *out_result);
#endif
