#ifndef GAME_FPS_HUD_TEXTS_H
#define GAME_FPS_HUD_TEXTS_H
#include "game/fps_hud_texts_defs.h"
#include "i18n/i18n_context.h"

typedef struct FpsHudTexts {
    char values[FPS_HUD_TEXT_COUNT][FPS_HUD_TEXT_CAPACITY];
    uint32_t locale_generation;
    bool is_loaded;
} FpsHudTexts;

ENGINE_NODISCARD EngineResult fps_hud_texts_refresh(I18nContext *i18n, FpsHudTexts *texts);
const char *fps_hud_text(const FpsHudTexts *texts, FpsHudTextId id);
#endif
