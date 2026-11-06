#ifndef GAME_FPS_SHOT_APPLY_H
#define GAME_FPS_SHOT_APPLY_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_feedback_events.h"
#include "game/fps_shot.h"

ENGINE_NODISCARD EngineResult fps_shot_apply_execute(
    FpsGame *game,
    const FpsShotResult *shot_result,
    FpsFeedbackWriter *feedback);

#endif
