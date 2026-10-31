#include "core/engine_subsystems.h"
#include <string.h>
#include "math/transform3d.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "physics/physics_3d/collider_3d_component.h"
#include "renderer/core/camera_defs.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_3d/mesh_3d_component.h"

static EngineResult reg_comp(EcsWorld *ecs, const char *name, size_t sz, size_t align, ComponentTypeId *out_id)
{
    ComponentDescriptor desc = { .name = name, .size = sz, .alignment = align };
    return ecs_world_register_component(ecs, &desc, out_id);
}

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

    res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_TRANSFORM, sizeof(Transform3D), _Alignof(Transform3D), &sub->transform_type);
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_SPRITE, sizeof(Sprite2DComponent), _Alignof(Sprite2DComponent), &sub->sprite_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_MESH, sizeof(StaticMesh3DComponent), _Alignof(StaticMesh3DComponent), &sub->mesh_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_CAMERA, sizeof(CameraComponent), _Alignof(CameraComponent), &sub->camera_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_RB2D, sizeof(RigidBody2DComponent), _Alignof(RigidBody2DComponent), &sub->rb2d_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_COL2D, sizeof(Collider2DComponent), _Alignof(Collider2DComponent), &sub->col2d_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_RB3D, sizeof(RigidBody3DComponent), _Alignof(RigidBody3DComponent), &sub->rb3d_type); }
    if (engine_result_is_ok(res)) { res = reg_comp(&sub->ecs, ENGINE_SUBSYSTEMS_NAME_COL3D, sizeof(Collider3DComponent), _Alignof(Collider3DComponent), &sub->col3d_type); }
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
