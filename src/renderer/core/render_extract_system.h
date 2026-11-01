#ifndef RENDERER_CORE_RENDER_EXTRACT_SYSTEM_H
#define RENDERER_CORE_RENDER_EXTRACT_SYSTEM_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "ecs/ecs_world.h"
#include "renderer/core/render_extract_system_defs.h"
#include "renderer/core/render_interpolation.h"
#include "renderer/passes_2d/sprite_batch_pass.h"
#include "renderer/passes_3d/forward_lit_pass.h"

ENGINE_NODISCARD EngineResult render_extract_system_sprites(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    SpriteBatchPass *sprite_pass);

ENGINE_NODISCARD EngineResult render_extract_system_sprites_interpolated(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    const RenderInterpolation *interp,
    float alpha,
    SpriteBatchPass *sprite_pass);

ENGINE_NODISCARD EngineResult render_extract_system_meshes(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId mesh_type,
    ForwardLitPass *forward_pass);

ENGINE_NODISCARD EngineResult render_extract_system_meshes_interpolated(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId mesh_type,
    const RenderInterpolation *interp,
    float alpha,
    ForwardLitPass *forward_pass);

#endif
