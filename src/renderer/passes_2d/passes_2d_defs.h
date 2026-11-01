#ifndef RENDERER_PASSES_2D_PASSES_2D_DEFS_H
#define RENDERER_PASSES_2D_PASSES_2D_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "math/aabb3.h"
#include "math/mat4.h"
#include "math/vec2.h"
#include "math/vec3.h"
#include "math/vec4.h"
#include "renderer/rhi/rhi_defs.h"

#define RENDER_LAYER_2D_BACKGROUND (0U)
#define RENDER_LAYER_2D_WORLD_BACK (1U)
#define RENDER_LAYER_2D_WORLD (2U)
#define RENDER_LAYER_2D_WORLD_FRONT (3U)
#define RENDER_LAYER_2D_FOREGROUND (4U)
#define RENDER_LAYER_2D_UI (5U)

#define SPRITE_VERTICES_PER_QUAD (4U)
#define SPRITE_INDICES_PER_QUAD (6U)
#define SPRITE_BATCH_DEFAULT_MAX_SPRITES (2048U)
#define SPRITE_BATCH_MAX_SPRITES_PER_SUB_BATCH (16384U)
#define SPRITE_BATCH_MAX_DRAWS (256U)
#define SPRITE_BATCH_NAME "sprite_batch_pass"
#define TILEMAP_PASS_NAME "tilemap_pass"

#define SPRITE_INDEX_0 (0U)
#define SPRITE_INDEX_1 (1U)
#define SPRITE_INDEX_2 (2U)
#define SPRITE_INDEX_3 (3U)
#define SPRITE_INDEX_4 (4U)
#define SPRITE_INDEX_5 (5U)

#define SPRITE_CORNER_0 (0U)
#define SPRITE_CORNER_1 (1U)
#define SPRITE_CORNER_2 (2U)
#define SPRITE_CORNER_3 (3U)

#define TILEMAP_CORNER_0 (0U)
#define TILEMAP_CORNER_1 (1U)
#define TILEMAP_CORNER_2 (2U)
#define TILEMAP_CORNER_3 (3U)

#define SPRITE_DEFAULT_SIZE (32.0f)
#define SPRITE_DEFAULT_LAYER ((uint8_t)RENDER_LAYER_2D_WORLD)

#define SPRITE_FLOAT_ZERO (0.0f)
#define SPRITE_FLOAT_HALF (0.5f)
#define SPRITE_FLOAT_ONE (1.0f)
#define SPRITE_U32_ZERO (0U)
#define SPRITE_U32_ONE (1U)
#define SPRITE_U32_TWO (2U)
#define SPRITE_U32_THREE (3U)
#define SPRITE_U32_FOUR (4U)
#define SPRITE_U32_FIVE (5U)

#define SPRITE_BATCH_VBO_BIND_ZERO (0U)
#define SPRITE_BATCH_TEX_BIND_ZERO (0U)
#define SPRITE_BATCH_SAMPLER_BIND_ZERO (0U)
#define SPRITE_BATCH_OFFSET_ZERO (0U)
#define SPRITE_BATCH_INT32_ZERO (0)
#define SPRITE_BATCH_INSTANCE_ONE (1U)
#define SPRITE_DEPTH_HALF_U16 (32768U)

#define TILEMAP_DEFAULT_CHUNK_SIZE (16U)
#define TILEMAP_DEFAULT_TILE_SIZE (32.0f)
#define TILEMAP_EMPTY_TILE (0U)
#define TILEMAP_CHUNK_ALIGN (_Alignof(bool))
#define TILEMAP_TILE_ALIGN (_Alignof(uint32_t))
#define TILEMAP_MAX_CHUNKS (1024U)

typedef struct SpriteVertex2D {
    Vec3 position;
    Vec2 uv;
    Vec4 color;
} SpriteVertex2D;

#define SPRITE_ALIGN_VERTEX (_Alignof(SpriteVertex2D))
#define SPRITE_ALIGN_INDEX (_Alignof(uint16_t))

#endif
