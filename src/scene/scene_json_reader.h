#ifndef SCENE_SCENE_JSON_READER_H
#define SCENE_SCENE_JSON_READER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "math/vec3.h"
#include "scene/scene_json_reader_defs.h"

typedef struct SceneJsonSlice {
    const char *data;
    size_t length;
} SceneJsonSlice;

ENGINE_NODISCARD bool scene_json_slice_equals(SceneJsonSlice slice, const char *text);
ENGINE_NODISCARD bool scene_json_slice_contains(SceneJsonSlice slice, const char *text);
ENGINE_NODISCARD bool scene_json_find_value(SceneJsonSlice object, const char *key, SceneJsonSlice *out_value);
ENGINE_NODISCARD bool scene_json_find_value_offsets(const char *object, size_t length, const char *key, size_t *out_start, size_t *out_length);
ENGINE_NODISCARD bool scene_json_find_array(SceneJsonSlice object, const char *key, SceneJsonSlice *out_array);
ENGINE_NODISCARD EngineResult scene_json_next_object(SceneJsonSlice array, size_t *cursor, SceneJsonSlice *out_object);
ENGINE_NODISCARD EngineResult scene_json_parse_f32(SceneJsonSlice value, float *out_value);
ENGINE_NODISCARD EngineResult scene_json_parse_u32(SceneJsonSlice value, uint32_t *out_value);
ENGINE_NODISCARD EngineResult scene_json_parse_bool(SceneJsonSlice value, bool *out_value);
ENGINE_NODISCARD EngineResult scene_json_find_f32(SceneJsonSlice object, const char *key, float fallback, float *out_value);
ENGINE_NODISCARD EngineResult scene_json_find_u32(SceneJsonSlice object, const char *key, uint32_t fallback, uint32_t *out_value);
ENGINE_NODISCARD EngineResult scene_json_find_bool(SceneJsonSlice object, const char *key, bool fallback, bool *out_value);
ENGINE_NODISCARD EngineResult scene_json_find_vec3(SceneJsonSlice object, const char *key_x, const char *key_y, const char *key_z, Vec3 fallback, Vec3 *out_value);
ENGINE_NODISCARD float scene_json_find_f32_or(const char *object, size_t length, const char *key, float fallback);
ENGINE_NODISCARD Vec3 scene_json_find_vec3_or(const char *object, size_t length, const char *key_x, const char *key_y, const char *key_z, Vec3 fallback);

#endif
