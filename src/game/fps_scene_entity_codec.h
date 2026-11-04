#ifndef GAME_FPS_SCENE_ENTITY_CODEC_H
#define GAME_FPS_SCENE_ENTITY_CODEC_H

#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_scene_entity_codec_defs.h"
#include "math/vec3.h"

ENGINE_NODISCARD uint32_t fps_scene_entity_resolve_role(const char *text, size_t length);
ENGINE_NODISCARD uint32_t fps_scene_entity_resolve_profile(const char *text, size_t length);
ENGINE_NODISCARD uint32_t fps_scene_entity_resolve_asset(const char *text, size_t length);
ENGINE_NODISCARD uint32_t fps_scene_entity_resolve_socket(const char *text, size_t length);
ENGINE_NODISCARD uint32_t fps_scene_entity_default_profile(uint32_t role);
ENGINE_NODISCARD uint32_t fps_scene_entity_default_asset(uint32_t role);
ENGINE_NODISCARD Vec3 fps_scene_entity_default_bounds(uint32_t role);

#endif
