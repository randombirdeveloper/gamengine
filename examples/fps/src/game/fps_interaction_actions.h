#ifndef GAME_FPS_INTERACTION_ACTIONS_H
#define GAME_FPS_INTERACTION_ACTIONS_H
#include "game/fps_interaction_state.h"
ENGINE_NODISCARD EngineResult fps_interaction_actions_execute(
    FpsInteractionState *state, struct FpsGame *game, const FpsInteractionFocus *focus, FpsFeedbackWriter *optional_feedback);
ENGINE_NODISCARD EngineResult fps_interaction_actions_evaluate(
    const FpsInteractionState *state, const struct FpsGame *game, float delta_time, FpsInteractionFocus *out_focus);
#endif
