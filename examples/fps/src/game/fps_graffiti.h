#ifndef GAME_FPS_GRAFFITI_H
#define GAME_FPS_GRAFFITI_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "game/fps_graffiti_defs.h"
#include "game/fps_hospital.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "renderer/passes_3d/decal_pass.h"

typedef struct FpsGraffitiDecal {
    Vec3 world_position;
    Vec3 world_normal;
    Vec3 tangent;
    Vec3 bitangent;
    float size;
    float uv_min_u;
    float uv_min_v;
    float uv_max_u;
    float uv_max_v;
    uint32_t color;
    uint32_t room_index;
    uint32_t cell_index;
    bool is_active;
} FpsGraffitiDecal;

typedef struct FpsGraffitiManager {
    FpsGraffitiDecal decals[FPS_GRAFFITI_MAX_DECALS];
    uint32_t decal_count;
    bool is_turkish;
} FpsGraffitiManager;

ENGINE_NODISCARD EngineResult fps_graffiti_init(
    FpsGraffitiManager *mgr,
    const FpsHospital *hospital,
    bool is_turkish);

ENGINE_NODISCARD EngineResult fps_graffiti_extract_instances(
    const FpsGraffitiManager *mgr,
    DecalPassInstance *out_instances,
    size_t capacity,
    size_t *out_count);

ENGINE_NODISCARD EngineResult fps_graffiti_get_decal(
    const FpsGraffitiManager *mgr,
    uint32_t index,
    const FpsGraffitiDecal **out_decal);

uint32_t fps_graffiti_get_count(
    const FpsGraffitiManager *mgr);

#endif
