#include "core/engine_subsystems.h"
#include <string.h>
#include "math/transform3d.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"

ENGINE_NODISCARD EngineResult engine_subsystems_init(
    EngineSubsystems *sub,
    Allocator *allocator,
    RhiDevice *rhi_dev)
{
    (void)rhi_dev;
    if (sub == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(sub, ENGINE_SUBSYSTEMS_MEMSET_ZERO, sizeof(EngineSubsystems));
    sub->allocator = allocator;

    EngineResult res = frame_arena_create(
        allocator,
        ENGINE_SUBSYSTEMS_FRAME_ARENA_CAPACITY,
        ENGINE_SUBSYSTEMS_FRAME_ARENA_ALIGNMENT,
        &sub->frame_arena);
    if (engine_result_is_error(res)) {
        return res;
    }
    sub->has_frame_arena = true;

    res = ecs_world_init(&sub->ecs, allocator, ENGINE_SUBSYSTEMS_ECS_INITIAL_CAPACITY);
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }
    sub->has_ecs = true;

    ComponentDescriptor tf_desc = {
        .name = ENGINE_SUBSYSTEMS_NAME_TRANSFORM,
        .size = sizeof(Transform3D),
        .alignment = _Alignof(Transform3D)
    };
    res = ecs_world_register_component(&sub->ecs, &tf_desc, &sub->transform_type);
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }

    ComponentDescriptor sp_desc = {
        .name = ENGINE_SUBSYSTEMS_NAME_SPRITE,
        .size = sizeof(Sprite2DComponent),
        .alignment = _Alignof(Sprite2DComponent)
    };
    res = ecs_world_register_component(&sub->ecs, &sp_desc, &sub->sprite_type);
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }

    ComponentDescriptor mesh_desc = {
        .name = ENGINE_SUBSYSTEMS_NAME_MESH,
        .size = sizeof(StaticMesh3DComponent),
        .alignment = _Alignof(StaticMesh3DComponent)
    };
    res = ecs_world_register_component(&sub->ecs, &mesh_desc, &sub->mesh_type);
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }

    res = world_2d_init(
        &sub->world2d,
        allocator,
        NULL,
        vec2_create(ENGINE_SUBSYSTEMS_GRAVITY_ZERO, ENGINE_SUBSYSTEMS_GRAVITY_2D_Y));
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }
    sub->has_world2d = true;

    res = world_3d_init(
        &sub->world3d,
        allocator,
        vec3_create(
            ENGINE_SUBSYSTEMS_GRAVITY_ZERO,
            ENGINE_SUBSYSTEMS_GRAVITY_3D_Y,
            ENGINE_SUBSYSTEMS_GRAVITY_ZERO));
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }
    sub->has_world3d = true;

    res = render_graph_init(&sub->render_graph, allocator);
    if (engine_result_is_error(res)) {
        engine_subsystems_cleanup(sub);
        return res;
    }
    sub->has_render_graph = true;

    sub->is_initialized = true;
    return ENGINE_RESULT_OK;
}

EngineResult engine_subsystems_cleanup(
    EngineSubsystems *sub)
{
    if (sub == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (sub->has_render_graph) {
        engine_result_ignore(render_graph_cleanup(&sub->render_graph));
        sub->has_render_graph = false;
    }
    if (sub->has_world3d) {
        engine_result_ignore(world_3d_cleanup(&sub->world3d));
        sub->has_world3d = false;
    }
    if (sub->has_world2d) {
        engine_result_ignore(world_2d_cleanup(&sub->world2d));
        sub->has_world2d = false;
    }
    if (sub->has_ecs) {
        ecs_world_cleanup(&sub->ecs);
        sub->has_ecs = false;
    }
    if (sub->has_frame_arena) {
        engine_result_ignore(frame_arena_destroy(&sub->frame_arena));
        sub->has_frame_arena = false;
    }
    sub->is_initialized = false;
    sub->allocator = NULL;
    return ENGINE_RESULT_OK;
}
