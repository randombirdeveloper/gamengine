#ifndef GAME_FPS_GAME_ITEMS_H
#define GAME_FPS_GAME_ITEMS_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_game_input_types.h"
#include "game/fps_feedback_events.h"
#include "game/fps_throwables.h"

struct FpsGame;

ENGINE_NODISCARD EngineResult fps_game_items_step_actions(
    struct FpsGame *game,
    const FpsGameInput *input,
    float delta_time,
    FpsFeedbackWriter *feedback);

ENGINE_NODISCARD EngineResult fps_game_items_apply_explosion(
    struct FpsGame *game, const FpsThrowableExplosion *explosion, FpsFeedbackWriter *feedback);
#endif
