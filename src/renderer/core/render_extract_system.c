#include "renderer/core/render_extract_system.h"
#include "ecs/ecs_query.h"

ENGINE_NODISCARD EngineResult render_extract_system_sprites_interpolated(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    const RenderInterpolation *interp,
    float alpha,
    SpriteBatchPass *sprite_pass)
{
    if (world == NULL || sprite_pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ComponentTypeId inc[RENDER_EXTRACT_COUNT_TWO] = { transform_type, sprite_type };
    EcsQuery query;
    EngineResult q_res = ecs_query_init(
        &query,
        world,
        inc,
        RENDER_EXTRACT_COUNT_TWO,
        NULL,
        RENDER_EXTRACT_COUNT_ZERO);
    if (engine_result_is_error(q_res)) {
        return q_res;
    }
    EntityId ent;
    while (ecs_query_next(&query, &ent)) {
        const Transform3D *tf = (const Transform3D *)ecs_world_get(world, ent, transform_type);
        const Sprite2DComponent *sp = (const Sprite2DComponent *)ecs_world_get(world, ent, sprite_type);
        if (tf != NULL && sp != NULL && sp->visible) {
            Transform3D eval_tf = *tf;
            if (interp != NULL) {
                engine_result_ignore(render_interpolation_evaluate(
                    interp,
                    ent,
                    tf,
                    alpha,
                    &eval_tf));
            }
            EngineResult s_res = sprite_batch_pass_submit(sprite_pass, sp, &eval_tf);
            if (engine_result_is_error(s_res)) {
                return s_res;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_extract_system_sprites(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId sprite_type,
    SpriteBatchPass *sprite_pass)
{
    return render_extract_system_sprites_interpolated(
        world,
        transform_type,
        sprite_type,
        NULL,
        RENDER_EXTRACT_ALPHA_DEFAULT,
        sprite_pass);
}

ENGINE_NODISCARD EngineResult render_extract_system_meshes_interpolated(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId mesh_type,
    const RenderInterpolation *interp,
    float alpha,
    ForwardLitPass *forward_pass)
{
    if (world == NULL || forward_pass == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    ComponentTypeId inc[RENDER_EXTRACT_COUNT_TWO] = { transform_type, mesh_type };
    EcsQuery query;
    EngineResult q_res = ecs_query_init(
        &query,
        world,
        inc,
        RENDER_EXTRACT_COUNT_TWO,
        NULL,
        RENDER_EXTRACT_COUNT_ZERO);
    if (engine_result_is_error(q_res)) {
        return q_res;
    }
    EntityId ent;
    while (ecs_query_next(&query, &ent)) {
        const Transform3D *tf = (const Transform3D *)ecs_world_get(world, ent, transform_type);
        const StaticMesh3DComponent *mesh = (const StaticMesh3DComponent *)ecs_world_get(world, ent, mesh_type);
        if (tf != NULL && mesh != NULL && mesh->visible) {
            Transform3D eval_tf = *tf;
            if (interp != NULL) {
                engine_result_ignore(render_interpolation_evaluate(
                    interp,
                    ent,
                    tf,
                    alpha,
                    &eval_tf));
            }
            EngineResult s_res = forward_lit_pass_submit_mesh(forward_pass, mesh, &eval_tf);
            if (engine_result_is_error(s_res)) {
                return s_res;
            }
        }
    }
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult render_extract_system_meshes(
    const EcsWorld *world,
    ComponentTypeId transform_type,
    ComponentTypeId mesh_type,
    ForwardLitPass *forward_pass)
{
    return render_extract_system_meshes_interpolated(
        world,
        transform_type,
        mesh_type,
        NULL,
        RENDER_EXTRACT_ALPHA_DEFAULT,
        forward_pass);
}
