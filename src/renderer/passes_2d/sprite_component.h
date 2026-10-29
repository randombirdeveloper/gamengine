#ifndef RENDERER_PASSES_2D_SPRITE_COMPONENT_H
#define RENDERER_PASSES_2D_SPRITE_COMPONENT_H

#include "core/compiler_attributes.h"
#include "math/transform3d.h"
#include "renderer/passes_2d/passes_2d_defs.h"

typedef struct Sprite2DComponent {
    RhiTextureHandle texture;
    Vec2 size;
    Vec2 pivot;
    Vec2 uv_min;
    Vec2 uv_max;
    Vec4 color_tint;
    uint8_t layer;
    bool visible;
    bool flip_x;
    bool flip_y;
} Sprite2DComponent;

ENGINE_NODISCARD EngineResult sprite_component_init(Sprite2DComponent *comp);

ENGINE_NODISCARD EngineResult sprite_component_set_region(
    Sprite2DComponent *comp,
    float u_min,
    float v_min,
    float u_max,
    float v_max);

ENGINE_NODISCARD EngineResult sprite_component_set_size(
    Sprite2DComponent *comp,
    float width,
    float height);

ENGINE_NODISCARD EngineResult sprite_component_set_pivot(
    Sprite2DComponent *comp,
    float pivot_x,
    float pivot_y);

ENGINE_NODISCARD EngineResult sprite_component_set_tint(
    Sprite2DComponent *comp,
    Vec4 tint);

ENGINE_NODISCARD EngineResult sprite_component_compute_bounds(
    const Sprite2DComponent *comp,
    const Transform3D *transform,
    AABB3 *out_bounds);

ENGINE_NODISCARD EngineResult sprite_component_generate_vertices(
    const Sprite2DComponent *comp,
    const Transform3D *transform,
    SpriteVertex2D out_vertices[SPRITE_VERTICES_PER_QUAD]);

#endif
