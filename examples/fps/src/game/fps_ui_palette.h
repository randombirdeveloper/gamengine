#ifndef GAME_FPS_UI_PALETTE_H
#define GAME_FPS_UI_PALETTE_H
#include "config/config_store.h"
#include "game/fps_ui_palette_defs.h"
typedef struct FpsUiPalette {
    Vec4 background;
    Vec4 surface;
    Vec4 raised;
    Vec4 border;
    Vec4 text;
    Vec4 muted;
    Vec4 accent;
    Vec4 teal;
    Vec4 danger;
    Vec4 armor;
} FpsUiPalette;
ENGINE_NODISCARD EngineResult fps_ui_palette_default(FpsUiPalette *palette);
ENGINE_NODISCARD EngineResult fps_ui_palette_load(const ConfigStore *store, FpsUiPalette *palette);
#endif
