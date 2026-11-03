#ifndef GAME_FPS_AUDIO_PLAYBACK_H
#define GAME_FPS_AUDIO_PLAYBACK_H

#include "game/fps_game_module.h"

ENGINE_NODISCARD EngineResult fps_audio_playback_load(FpsGameModule *module);
ENGINE_NODISCARD EngineResult fps_game_module_play_audio(FpsGameModule *module, uint32_t event);
void fps_audio_playback_queue(FpsGameModule *module, uint32_t event);
void fps_audio_playback_shutdown(FpsGameModule *module);

#endif
