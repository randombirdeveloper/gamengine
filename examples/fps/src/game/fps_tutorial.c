#include "game/fps_tutorial.h"
#include <stdio.h>
#include <string.h>

EngineResult fps_tutorial_init(
    FpsTutorialState *state,
    uint32_t initial_seen_mask)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(state, (int)FPS_TUTORIAL_U32_ZERO, sizeof(FpsTutorialState));
    state->seen_facts_mask = initial_seen_mask;
    return ENGINE_RESULT_OK;
}

static const char *resolve_fact_key(uint32_t fact)
{
    if (fact == FPS_TUTORIAL_FACT_INTERACT) {
        return FPS_TUTORIAL_FMT_INTERACT;
    }
    if (fact == FPS_TUTORIAL_FACT_PICKUP_WEAPON) {
        return FPS_TUTORIAL_FMT_PICKUP;
    }
    if (fact == FPS_TUTORIAL_FACT_RELOAD) {
        return FPS_TUTORIAL_FMT_RELOAD;
    }
    if (fact == FPS_TUTORIAL_FACT_FLASH) {
        return FPS_TUTORIAL_FMT_FLASH;
    }
    if (fact == FPS_TUTORIAL_FACT_GRENADE) {
        return FPS_TUTORIAL_FMT_GRENADE;
    }
    if (fact == FPS_TUTORIAL_FACT_CUBE_THROW) {
        return FPS_TUTORIAL_FMT_THROW;
    }
    if (fact == FPS_TUTORIAL_FACT_CHECKPOINT) {
        return FPS_TUTORIAL_FMT_CHECKPOINT;
    }
    return FPS_TUTORIAL_FMT_MOVE;
}

EngineResult fps_tutorial_trigger_fact(
    FpsTutorialState *state,
    uint32_t fact)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if ((state->seen_facts_mask & fact) != FPS_TUTORIAL_U32_ZERO) {
        if (state->has_active_prompt && state->active_fact == fact) {
            return fps_tutorial_dismiss_active(state);
        }
        return ENGINE_RESULT_OK;
    }
    state->seen_facts_mask |= fact;
    state->active_fact = fact;
    state->has_active_prompt = true;

    const char *key = resolve_fact_key(fact);
    size_t len = strlen(key);
    size_t copy_len = (len < FPS_TUTORIAL_MAX_PROMPT_LEN - FPS_TUTORIAL_SZ_ONE)
        ? len : (FPS_TUTORIAL_MAX_PROMPT_LEN - FPS_TUTORIAL_SZ_ONE);
    memcpy(state->prompt_key, key, copy_len);
    state->prompt_key[copy_len] = FPS_TUTORIAL_CHAR_NULL;
    return ENGINE_RESULT_OK;
}

EngineResult fps_tutorial_dismiss_active(FpsTutorialState *state)
{
    if (state == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    state->has_active_prompt = false;
    state->active_fact = FPS_TUTORIAL_U32_ZERO;
    state->prompt_key[FPS_TUTORIAL_U32_ZERO] = FPS_TUTORIAL_CHAR_NULL;
    return ENGINE_RESULT_OK;
}

bool fps_tutorial_has_seen_fact(
    const FpsTutorialState *state,
    uint32_t fact)
{
    if (state == NULL) {
        return false;
    }
    return (state->seen_facts_mask & fact) != FPS_TUTORIAL_U32_ZERO;
}

EngineResult fps_tutorial_resolve_prompt(
    const FpsTutorialState *state,
    const InputActionMap *bindings,
    char *out_prompt,
    size_t capacity)
{
    (void)bindings;
    if (state == NULL || out_prompt == NULL || capacity == FPS_TUTORIAL_SZ_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!state->has_active_prompt) {
        out_prompt[FPS_TUTORIAL_U32_ZERO] = FPS_TUTORIAL_CHAR_NULL;
        return ENGINE_RESULT_OK;
    }
    const char *key = (state->active_fact != FPS_TUTORIAL_U32_ZERO)
        ? resolve_fact_key(state->active_fact)
        : state->prompt_key;
    size_t len = strlen(key);
    if (len + FPS_TUTORIAL_SZ_ONE > capacity) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    memcpy(out_prompt, key, len);
    out_prompt[len] = FPS_TUTORIAL_CHAR_NULL;
    return ENGINE_RESULT_OK;
}
