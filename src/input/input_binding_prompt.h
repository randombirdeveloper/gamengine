#ifndef INPUT_INPUT_BINDING_PROMPT_H
#define INPUT_INPUT_BINDING_PROMPT_H

#include "i18n/i18n_context.h"
#include "input/input_action_map.h"

ENGINE_NODISCARD EngineResult input_binding_prompt_get(const InputActionMap *map, I18nContext *i18n,
    StringView action_name, StringView *out_text);

#endif
