#ifndef GAME_FPS_SCENE_JSON_H
#define GAME_FPS_SCENE_JSON_H

#include <stddef.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "game/fps_hospital.h"
#include "game/fps_scene_bindings.h"

ENGINE_NODISCARD EngineResult fps_scene_bindings_load_json(
    EcsWorld *ecs,
    const FpsSceneComponentTypes *types,
    const FpsHospital *default_hospital,
    const char *json_text,
    size_t text_length);

#endif
