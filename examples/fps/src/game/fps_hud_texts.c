#include "game/fps_hud_texts.h"
#include <string.h>
#include "core/core_defs.h"
#include "game/fps_defs.h"
#include "game/fps_input_defs.h"

EngineResult fps_hud_texts_refresh(I18nContext *i18n, FpsHudTexts *texts)
{
    if (i18n == NULL || texts == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    uint32_t generation = i18n_locale_generation(i18n);
    if (texts->is_loaded && texts->locale_generation == generation) { return ENGINE_RESULT_OK; }
    static const char *const keys[FPS_HUD_TEXT_COUNT] = FPS_HUD_LOCALE_KEYS;
    FpsHudTexts next = {0};
    for (uint32_t index = U32_ZERO; index < FPS_HUD_TEXT_COUNT; index += U32_ONE) {
        StringView value = {0};
        EngineResult status = i18n_get_text_by_key(i18n, string_view_from_cstr(keys[index]), &value);
        if (status != ENGINE_RESULT_OK) { return status; }
        if (value.length_bytes >= FPS_HUD_TEXT_CAPACITY) { return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED; }
        if (string_view_is_empty(value)) { return ENGINE_RESULT_ERR_I18N_LOCALE_NOT_LOADED; }
        memcpy(next.values[index], value.bytes, value.length_bytes);
        next.values[index][value.length_bytes] = CHAR_NULL_TERMINATOR;
    }
    next.locale_generation = generation;
    next.is_loaded = true;
    *texts = next;
    return ENGINE_RESULT_OK;
}

const char *fps_hud_text(const FpsHudTexts *texts, FpsHudTextId id)
{
    if (texts == NULL || (uint32_t)id >= FPS_HUD_TEXT_COUNT) { return NULL; }
    return texts->values[id];
}

const char *fps_hud_room_name(I18nContext *i18n, uint32_t room_index, char *out_buf, size_t cap)
{
    static const char *const room_keys[FPS_HOSPITAL_ROOM_COUNT] = FPS_ROOM_LOCALE_KEYS;
    uint32_t idx = room_index < FPS_HOSPITAL_ROOM_COUNT ? room_index : FPS_U32_ZERO;
    if (i18n != NULL && out_buf != NULL && cap > SIZE_ONE) {
        StringView val = {0};
        if (i18n_get_text_by_key(i18n, string_view_from_cstr(room_keys[idx]), &val) == ENGINE_RESULT_OK &&
            !string_view_is_empty(val)) {
            size_t len = val.length_bytes < cap - SIZE_ONE ? val.length_bytes : cap - SIZE_ONE;
            memcpy(out_buf, val.bytes, len);
            out_buf[len] = CHAR_NULL_TERMINATOR;
            return out_buf;
        }
    }
    return room_keys[idx];
}
