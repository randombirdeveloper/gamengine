#ifndef RENDERER_CORE_RENDER_INTERPOLATION_H
#define RENDERER_CORE_RENDER_INTERPOLATION_H

#include "ecs/ecs_world.h"
#include "renderer/core/render_interpolation_defs.h"

ENGINE_NODISCARD EngineResult render_interpolation_init(
    RenderInterpolation *interp,
    Allocator *allocator,
    size_t initial_capacity);

void render_interpolation_cleanup(
    RenderInterpolation *interp);

ENGINE_NODISCARD EngineResult render_interpolation_reset(
    RenderInterpolation *interp);

ENGINE_NODISCARD EngineResult render_interpolation_pre_step(
    RenderInterpolation *interp,
    const EcsWorld *world,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult render_interpolation_post_step(
    RenderInterpolation *interp,
    const EcsWorld *world,
    ComponentTypeId transform_type);

ENGINE_NODISCARD EngineResult render_interpolation_snap_entity(
    RenderInterpolation *interp,
    EntityId entity,
    const Transform3D *pose);

ENGINE_NODISCARD EngineResult render_interpolation_evaluate(
    const RenderInterpolation *interp,
    EntityId entity,
    const Transform3D *fallback_pose,
    float alpha,
    Transform3D *out_pose);

ENGINE_NODISCARD bool render_interpolation_has_entity(
    const RenderInterpolation *interp,
    EntityId entity);

ENGINE_NODISCARD size_t render_interpolation_active_count(
    const RenderInterpolation *interp);

ENGINE_NODISCARD size_t render_interpolation_capacity(
    const RenderInterpolation *interp);

#endif
