#include "physics/common/physics_ecs_bridge.h"

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_2d(
    World2D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt)
{
    if (world == NULL || ecs == NULL || dt < PHYSICS_BRIDGE_DELTA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = world_2d_sync_from_ecs(world, ecs, transform_type);
    if (engine_result_is_error(res)) {
        return res;
    }
    res = world_2d_step(world, dt);
    if (engine_result_is_error(res)) {
        return res;
    }
    return world_2d_sync_to_ecs(world, ecs, transform_type);
}

ENGINE_NODISCARD EngineResult physics_ecs_bridge_step_3d(
    World3D *world,
    EcsWorld *ecs,
    ComponentTypeId transform_type,
    float dt)
{
    if (world == NULL || ecs == NULL || dt < PHYSICS_BRIDGE_DELTA_MIN) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult res = world_3d_sync_from_ecs(world, ecs, transform_type);
    if (engine_result_is_error(res)) {
        return res;
    }
    res = world_3d_step(world, dt);
    if (engine_result_is_error(res)) {
        return res;
    }
    return world_3d_sync_to_ecs(world, ecs, transform_type);
}
