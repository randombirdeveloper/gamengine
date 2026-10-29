#include "scene/scene_template.h"
#include "math/quat.h"
#include "math/transform3d.h"
#include "math/vec3.h"
#include "scene/scene_commands.h"

static EngineResult spawn_template_item(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    Vec3 pos,
    Vec3 scale,
    size_t *counter)
{
    Transform3D t = transform3d_create(pos, quat_identity(), scale);
    EntityId ent = ENTITY_ID_INVALID;
    EngineResult res = scene_cmd_spawn_entity(world, transform_type_id, &t, &ent);
    if (res == ENGINE_RESULT_OK) {
        *counter += (size_t)SCENE_TEMPLATE_ONE_U32;
    }
    return res;
}

static EngineResult generate_dungeon(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    size_t *counter)
{
    Vec3 p_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO);
    Vec3 p_scl = vec3_create(SCENE_TPL_F_ONE, SCENE_TPL_F_ONE, SCENE_TPL_F_ONE);
    EngineResult res = spawn_template_item(world, transform_type_id, p_pos, p_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 f_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO, SCENE_TPL_F_NEG_ONE);
    Vec3 f_scl = vec3_create(SCENE_TPL_F_TEN, SCENE_TPL_F_TEN, SCENE_TPL_F_ONE);
    res = spawn_template_item(world, transform_type_id, f_pos, f_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 l_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO, SCENE_TPL_F_FIVE);
    res = spawn_template_item(world, transform_type_id, l_pos, p_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 s_pos = vec3_create(SCENE_TPL_F_FIVE, SCENE_TPL_F_FIVE, SCENE_TPL_F_ZERO);
    return spawn_template_item(world, transform_type_id, s_pos, p_scl, counter);
}

static EngineResult generate_platformer(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    size_t *counter)
{
    Vec3 p_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ONE, SCENE_TPL_F_ZERO);
    Vec3 p_scl = vec3_create(SCENE_TPL_F_ONE, SCENE_TPL_F_ONE, SCENE_TPL_F_ONE);
    EngineResult res = spawn_template_item(world, transform_type_id, p_pos, p_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 c_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_TWO, SCENE_TPL_F_TEN);
    res = spawn_template_item(world, transform_type_id, c_pos, p_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 g_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_NEG_ONE, SCENE_TPL_F_ZERO);
    Vec3 g_scl = vec3_create(SCENE_TPL_F_TWENTY, SCENE_TPL_F_ONE, SCENE_TPL_F_ONE);
    res = spawn_template_item(world, transform_type_id, g_pos, g_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 k_pos = vec3_create(SCENE_TPL_F_THREE, SCENE_TPL_F_TWO, SCENE_TPL_F_ZERO);
    return spawn_template_item(world, transform_type_id, k_pos, p_scl, counter);
}

static EngineResult generate_sandbox(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    size_t *counter)
{
    Vec3 c_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_FIVE, SCENE_TPL_F_NEG_TEN);
    Vec3 c_scl = vec3_create(SCENE_TPL_F_ONE, SCENE_TPL_F_ONE, SCENE_TPL_F_ONE);
    EngineResult res = spawn_template_item(world, transform_type_id, c_pos, c_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 s_pos = vec3_create(SCENE_TPL_F_TEN, SCENE_TPL_F_TWENTY, SCENE_TPL_F_TEN);
    res = spawn_template_item(world, transform_type_id, s_pos, c_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 g_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO, SCENE_TPL_F_ZERO);
    Vec3 g_scl = vec3_create(SCENE_TPL_F_FIFTY, SCENE_TPL_F_ONE, SCENE_TPL_F_FIFTY);
    res = spawn_template_item(world, transform_type_id, g_pos, g_scl, counter);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    Vec3 b_pos = vec3_create(SCENE_TPL_F_ZERO, SCENE_TPL_F_ONE, SCENE_TPL_F_ZERO);
    return spawn_template_item(world, transform_type_id, b_pos, c_scl, counter);
}

EngineResult scene_template_generate(
    EcsWorld *world,
    ComponentTypeId transform_type_id,
    ComponentTypeId hier_type_id,
    SceneTemplateType template_type,
    size_t *out_spawned_count)
{
    (void)hier_type_id;
    if (world == NULL || out_spawned_count == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    size_t count = (size_t)SCENE_TEMPLATE_ZERO_U32;
    EngineResult res = ENGINE_RESULT_OK;

    switch (template_type) {
    case SCENE_TEMPLATE_EMPTY:
        break;
    case SCENE_TEMPLATE_2D_DUNGEON:
        res = generate_dungeon(world, transform_type_id, &count);
        break;
    case SCENE_TEMPLATE_2D_PLATFORMER:
        res = generate_platformer(world, transform_type_id, &count);
        break;
    case SCENE_TEMPLATE_3D_SANDBOX:
        res = generate_sandbox(world, transform_type_id, &count);
        break;
    default:
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    if (res == ENGINE_RESULT_OK) {
        *out_spawned_count = count;
    }
    return res;
}
