#include "input/input_binding_prompt.h"
#include "core/core_defs.h"
#include "input/input_binding_prompt_defs.h"

typedef struct InputPromptEntry {
    InputBindingType type;
    uint32_t code;
    const char *locale_key;
} InputPromptEntry;

EngineResult input_binding_prompt_get(const InputActionMap *map, I18nContext *i18n, StringView action_name, StringView *out_text)
{
    if (map == NULL || i18n == NULL || out_text == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    InputActionDesc action = {0};
    EngineResult status = input_action_map_find_action(map, action_name, &action);
    if (status != ENGINE_RESULT_OK) { return status; }
    const char *key = INPUT_BINDING_PROMPT_UNKNOWN;
    static const InputPromptEntry entries[] = INPUT_BINDING_PROMPT_ROWS;
    if (action.binding_count > SIZE_ZERO) {
        const InputBinding *binding = &action.bindings[INDEX_FIRST];
        for (size_t index = INDEX_FIRST; index < sizeof(entries) / sizeof(entries[INDEX_FIRST]); index += INDEX_STEP) {
            if (entries[index].type == binding->type && entries[index].code == binding->code) {
                key = entries[index].locale_key;
                break;
            }
        }
    }
    return i18n_get_text_by_key(i18n, string_view_from_cstr(key), out_text);
}
