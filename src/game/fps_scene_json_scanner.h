#ifndef GAME_FPS_SCENE_JSON_SCANNER_H
#define GAME_FPS_SCENE_JSON_SCANNER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "game/fps_scene_json_scanner_defs.h"
#include "math/vec3.h"

ENGINE_NODISCARD bool fps_scene_json_slice_contains(const char *s, size_t slen, const char *needle);
ENGINE_NODISCARD bool fps_scene_json_slice_equals(const char *s, size_t slen, const char *target);
ENGINE_NODISCARD float fps_scene_json_parse_float(const char *str, size_t len);
ENGINE_NODISCARD bool fps_scene_json_find_key(const char *b, size_t blen, const char *key, size_t *out_s, size_t *out_l);
ENGINE_NODISCARD size_t fps_scene_json_entity_own_len(const char *b, size_t blen);
ENGINE_NODISCARD float fps_scene_json_find_f32(const char *b, size_t blen, const char *key, float fallback);
ENGINE_NODISCARD Vec3 fps_scene_json_find_v3(const char *b, size_t blen, const char *kx, const char *ky, const char *kz, Vec3 def);

#endif
