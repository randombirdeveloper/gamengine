#include "ecs/ecs_transform_system.h"
#include "ecs/ecs_query.h"
#include "math/quat.h"
#include "math/transform3d.h"

ENGINE_NODISCARD EngineResult ecs_transform_system_update(
    EcsWorld *world,
    ComponentTypeId transform_type)
{
    if (world == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ComponentTypeId inc = transform_type;
    EcsQuery query;
    EngineResult q_res = ecs_query_init(&query, world, &inc, ECS_TRANSFORM_SYSTEM_COUNT_ONE, NULL, ECS_TRANSFORM_SYSTEM_COUNT_ZERO);
    if (engine_result_is_error(q_res)) {
        return q_res;
    }
    EntityId ent;
    while (ecs_query_next(&query, &ent)) {
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(world, ent, transform_type);
        if (tf != NULL) {
            tf->rotation = quat_normalize(tf->rotation);
        }
    }
    return ENGINE_RESULT_OK;
}
