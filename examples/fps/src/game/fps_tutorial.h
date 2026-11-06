#ifndef GAME_FPS_TUTORIAL_H
#define GAME_FPS_TUTORIAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_tutorial_defs.h"

typedef struct InputActionMap InputActionMap;

typedef struct FpsTutorialState {
    uint32_t seen_facts_mask;
    uint32_t active_fact;
    bool has_active_prompt;
    char prompt_key[FPS_TUTORIAL_MAX_PROMPT_LEN];
} FpsTutorialState;

ENGINE_NODISCARD EngineResult fps_tutorial_init(
    FpsTutorialState *state,
    uint32_t initial_seen_mask);

ENGINE_NODISCARD EngineResult fps_tutorial_trigger_fact(
    FpsTutorialState *state,
    uint32_t fact);

ENGINE_NODISCARD EngineResult fps_tutorial_dismiss_active(
    FpsTutorialState *state);

ENGINE_NODISCARD bool fps_tutorial_has_seen_fact(
    const FpsTutorialState *state,
    uint32_t fact);

ENGINE_NODISCARD EngineResult fps_tutorial_resolve_prompt(
    const FpsTutorialState *state,
    const InputActionMap *bindings,
    char *out_prompt,
    size_t capacity);

#endif
