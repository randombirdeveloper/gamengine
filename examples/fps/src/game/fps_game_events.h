#ifndef GAME_FPS_GAME_EVENTS_H
#define GAME_FPS_GAME_EVENTS_H

#include "game/fps_game_module.h"
#include "game/fps_audio_playback.h"

typedef enum FpsApplicationAction {
    FPS_APPLICATION_PAUSE,
    FPS_APPLICATION_RESTART,
    FPS_APPLICATION_LOCALE
} FpsApplicationAction;

ENGINE_NODISCARD EngineResult fps_game_module_apply_application_action(FpsGameModule *module, FpsApplicationAction action);

#endif
