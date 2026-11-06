#include "game/fps_ui_palette.h"
#include <math.h>
#include "core/core_defs.h"

EngineResult fps_ui_palette_default(FpsUiPalette *palette)
{
    if (palette == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    *palette = (FpsUiPalette)FPS_PALETTE_DEFAULTS;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ui_palette_load(const ConfigStore *store, FpsUiPalette *palette)
{
    if (store == NULL || palette == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    FpsUiPalette next = *palette;
    Vec4 *fields[] = {&next.background, &next.surface, &next.raised, &next.border, &next.text,
        &next.muted, &next.accent, &next.teal, &next.danger, &next.armor};
    static const char *const keys[] = FPS_PALETTE_KEYS;
    size_t present = SIZE_ZERO;
    size_t count = sizeof(fields) / sizeof(fields[INDEX_FIRST]);
    for (size_t index = INDEX_FIRST; index < count; index += INDEX_STEP) {
        double channels[FPS_PALETTE_CHANNEL_COUNT] = CORE_ZERO_INIT;
        EngineResult status = config_store_get_tuple(store, string_view_from_cstr(keys[index]), FPS_PALETTE_CHANNEL_COUNT, channels);
        if (status == ENGINE_RESULT_ERR_NOT_FOUND) { continue; }
        if (status != ENGINE_RESULT_OK) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
        for (size_t channel = INDEX_FIRST; channel < FPS_PALETTE_CHANNEL_COUNT; channel += INDEX_STEP) {
            if (!isfinite(channels[channel]) || channels[channel] < DOUBLE_ZERO || channels[channel] > FPS_PALETTE_CHANNEL_MAX) {
                return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
            }
        }
        *fields[index] = (Vec4){(float)channels[U32_ZERO], (float)channels[U32_ONE], (float)channels[U32_TWO], (float)channels[FPS_PALETTE_ALPHA_INDEX]};
        present += SIZE_ONE;
    }
    if (present != SIZE_ZERO && present != count) { return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION; }
    *palette = next;
    return ENGINE_RESULT_OK;
}
