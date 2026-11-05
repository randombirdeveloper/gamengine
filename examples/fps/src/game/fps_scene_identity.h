#ifndef GAME_FPS_SCENE_IDENTITY_H
#define GAME_FPS_SCENE_IDENTITY_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_scene_identity_defs.h"

ENGINE_NODISCARD EngineResult fps_scene_identity_validate(const char *json_text, size_t text_length);

#endif
