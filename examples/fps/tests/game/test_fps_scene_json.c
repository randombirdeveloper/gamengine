#include "game/test_fps_scene_json.h"
#include <string.h>
#include "core/core_defs.h"
#include "ecs/ecs_world.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_monster_defs.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_scene_json_defs.h"
#include "vfs/vfs_backend_os.h"
#include "vfs/vfs_context.h"

static void test_json_load_and_editor_roundtrip(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_LEGACY_SCENE, strlen(TEST_JSON_LEGACY_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_TRUE(context, hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked);

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_EDITOR_SCENE, strlen(TEST_JSON_EDITOR_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].position.x, TEST_JSON_DOOR0_X, TEST_JSON_EPSILON);
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, TEST_JSON_EXPECTED_PROPS);

    uint32_t gurney_count = FPS_U32_ZERO;
    uint32_t fridge_count = FPS_U32_ZERO;
    for (uint32_t i = FPS_U32_ZERO; i < hospital.prop_instance_count; i += FPS_U32_ONE) {
        if (hospital.prop_instances[i].role_id == FPS_INTERACTABLE_ROLE_GURNEY) { gurney_count += FPS_U32_ONE; }
        if (hospital.prop_instances[i].role_id == FPS_INTERACTABLE_ROLE_FRIDGE) { fridge_count += FPS_U32_ONE; }
    }
    TEST_CHECK_U32_EQ(context, gurney_count, FPS_U32_TWO);
    TEST_CHECK_U32_EQ(context, fridge_count, FPS_U32_TWO);
    ecs_world_cleanup(&ecs);
}

static void test_json_errors(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(NULL, &types, &hospital, TEST_JSON_EDITOR_SCENE, strlen(TEST_JSON_EDITOR_SCENE)), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    uint32_t initial_count = (uint32_t)ecs.sparse_sets[types.interactable_type].dense_count;
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_PROFILE, strlen(TEST_JSON_BAD_PROFILE)), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_U32_EQ(context, (uint32_t)ecs.sparse_sets[types.interactable_type].dense_count, initial_count);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_ROLE, strlen(TEST_JSON_BAD_ROLE)), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_BAD_ASSET, strlen(TEST_JSON_BAD_ASSET)), ENGINE_RESULT_ERR_NOT_FOUND);
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_DUPLICATE_ID, strlen(TEST_JSON_DUPLICATE_ID)), ENGINE_RESULT_ERR_ALREADY_EXISTS);
    uint32_t count_before_duplicate = (uint32_t)ecs.sparse_sets[types.interactable_type].dense_count;
    TEST_CHECK_RESULT(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_DUPLICATE_PID, strlen(TEST_JSON_DUPLICATE_PID)), ENGINE_RESULT_ERR_ALREADY_EXISTS);
    TEST_CHECK_U32_EQ(context, (uint32_t)ecs.sparse_sets[types.interactable_type].dense_count, count_before_duplicate);
    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_EXACT_PID, strlen(TEST_JSON_EXACT_PID)));
    const EcsSparseSet *interactables = &ecs.sparse_sets[types.interactable_type];
    bool found_exact_pid = false;
    for (size_t index = INDEX_FIRST; index < interactables->dense_count; index += INDEX_STEP) {
        const FpsInteractableComponent *component = (const FpsInteractableComponent *)ecs_world_get(&ecs, interactables->dense_entities[index], types.interactable_type);
        if (component != NULL && component->persistent_id == TEST_JSON_EXACT_PERSISTENT_ID) { found_exact_pid = true; }
    }
    TEST_CHECK_TRUE(context, found_exact_pid);
    ecs_world_cleanup(&ecs);
}

static void test_json_target_and_duplicate_ids(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_TARGET_SCENE, strlen(TEST_JSON_TARGET_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, FPS_U32_ONE);
    TEST_CHECK_U32_EQ(context, hospital.prop_instances[INDEX_FIRST].role_id, FPS_INTERACTABLE_ROLE_TRAINING_TARGET);
    TEST_CHECK_U32_EQ(context, hospital.prop_instances[INDEX_FIRST].model_kind, FPS_HOSPITAL_PROP_TRAINING_TARGET);

    FpsSurfaceList room_surfaces = {0};
    TEST_CHECK_OK(context, fps_surface_query_room(&hospital, TEST_JSON_TARGET_ROOM_IDX, &room_surfaces));
    for (size_t s = INDEX_FIRST; s < room_surfaces.count; s += INDEX_STEP) {
        TEST_CHECK_TRUE(context, room_surfaces.entries[s].kind != FPS_SURFACE_PROP);
    }

    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->hospital = hospital;
    TEST_CHECK_OK(context, fps_game_spawn_monsters(game));
    bool found_target = false;
    for (uint32_t i = FPS_U32_ZERO; i < game->monster_count; i += FPS_U32_ONE) {
        if (game->monsters[i].role == FPS_MONSTER_ROLE_TRAINING) {
            found_target = true;
            TEST_CHECK_FLOAT_NEAR(context, game->monsters[i].position.z, TEST_JSON_TARGET_POS_Z, TEST_JSON_EPSILON);
        }
    }
    TEST_CHECK_TRUE(context, found_target);
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_JSON_TARGET_PLAYER_Z);
    game->player.yaw_degrees = FPS_F32_ZERO;
    game->player.pitch_degrees = FPS_F32_ZERO;
    FpsInteractionFocus focus = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(
        &game->interaction.config, &game->player, &game->hospital,
        game->monsters, game->monster_count, false, FPS_U32_ZERO, NULL, FPS_F32_ZERO, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, focus.target_kind, FPS_FOCUS_TARGET_TRAINING_TARGET);
    TEST_CHECK_U32_EQ(context, focus.action_kind, FPS_INTERACT_ACTION_TARGET_RESET);
    TEST_CHECK_OK(context, fps_game_destroy(game));

    EcsWorld prop_ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&prop_ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes prop_types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&prop_ecs, NULL, &prop_types));
    FpsHospital prop_hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&prop_hospital));
    prop_hospital.has_props = true;
    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&prop_ecs, &prop_types, &prop_hospital, TEST_JSON_TARGET_SCENE, strlen(TEST_JSON_TARGET_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&prop_ecs, &prop_types, &prop_hospital));
    TEST_CHECK_U32_EQ(context, prop_hospital.prop_instance_count, TEST_JSON_EXPECTED_DEFAULT_PLUS_TARGET_PROPS);

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&prop_ecs, &prop_types, &prop_hospital, TEST_JSON_MIXED_SCENE, strlen(TEST_JSON_MIXED_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&prop_ecs, &prop_types, &prop_hospital));
    TEST_CHECK_U32_EQ(context, prop_hospital.prop_instance_count, TEST_JSON_EXPECTED_MIXED_PROPS);

    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&prop_ecs, &prop_types, &prop_hospital, TEST_JSON_TARGET_SCENE, strlen(TEST_JSON_TARGET_SCENE)));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&prop_ecs, &prop_types, &prop_hospital));
    TEST_CHECK_U32_EQ(context, prop_hospital.prop_instance_count, TEST_JSON_EXPECTED_DEFAULT_PLUS_TARGET_PROPS);
    ecs_world_cleanup(&prop_ecs);
    ecs_world_cleanup(&ecs);
}

static void test_json_nested_transform_and_fields(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, TEST_JSON_NESTED, strlen(TEST_JSON_NESTED)));
    const EcsSparseSet *set = &ecs.sparse_sets[types.interactable_type];
    bool found = false;
    for (size_t index = INDEX_FIRST; index < set->dense_count; index += INDEX_STEP) {
        EntityId entity = set->dense_entities[index];
        const FpsInteractableComponent *component = (const FpsInteractableComponent *)ecs_world_get(&ecs, entity, types.interactable_type);
        const Transform3D *transform = (const Transform3D *)ecs_world_get(&ecs, entity, types.transform_type);
        if (component == NULL || transform == NULL || component->persistent_id != TEST_JSON_NESTED_PERSISTENT_ID) { continue; }
        found = true;
        TEST_CHECK_FLOAT_NEAR(context, transform->position.x, TEST_JSON_NESTED_WORLD_X, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, transform->position.y, TEST_JSON_NESTED_WORLD_Y, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, transform->position.z, TEST_JSON_NESTED_WORLD_Z, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, transform->scale.x, TEST_JSON_NESTED_SCALE_X, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, transform->scale.y, TEST_JSON_NESTED_SCALE_Y, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, transform->scale.z, TEST_JSON_NESTED_SCALE_Z, TEST_JSON_EPSILON);
        TEST_CHECK_U32_EQ(context, component->primary_socket_id, FPS_INTERACT_SOCKET_GURNEY_LYING);
        TEST_CHECK_U32_EQ(context, component->secondary_socket_id, FPS_INTERACT_SOCKET_GURNEY_EXIT_RIGHT);
        TEST_CHECK_FLOAT_NEAR(context, component->reach_distance, TEST_JSON_NESTED_REACH, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, component->local_bounds_size.x, TEST_JSON_NESTED_BOUNDS_X, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, component->local_bounds_size.y, TEST_JSON_NESTED_BOUNDS_Y, TEST_JSON_EPSILON);
        TEST_CHECK_FLOAT_NEAR(context, component->local_bounds_size.z, TEST_JSON_NESTED_BOUNDS_Z, TEST_JSON_EPSILON);
        TEST_CHECK_TRUE(context, !component->is_enabled);
    }
    TEST_CHECK_TRUE(context, found);
    ecs_world_cleanup(&ecs);
}

static void test_json_editor_native_parity_fixture(TestCaseContext *context)
{
    VfsContext vfs = {0};
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    VfsBackendOs *backend = NULL;
    TEST_CHECK_OK(context, vfs_backend_os_create(context->allocator, string_view_from_cstr(TEST_JSON_PARITY_ROOT), true, &backend));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_JSON_PARITY_SCHEME), I32_ZERO, vfs_backend_os_as_backend(backend), true));
    uint8_t *bytes = NULL;
    size_t byte_count = SIZE_ZERO;
    TEST_CHECK_OK(context, vfs_context_read_entire_file(&vfs, string_view_from_cstr(TEST_JSON_PARITY_URI), context->allocator, &bytes, &byte_count));
    EcsWorld ecs = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_JSON_ECS_CAPACITY));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, NULL, &types));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_scene_bindings_load_json(&ecs, &types, &hospital, (const char *)bytes, byte_count));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, TEST_JSON_PARITY_EXPECTED_PROPS);
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].position.x, TEST_JSON_PARITY_DOOR_A_X, TEST_JSON_EPSILON);
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].position.z, TEST_JSON_PARITY_DOOR_A_Z, TEST_JSON_EPSILON);
    uint32_t gurneys = FPS_U32_ZERO, fridges = FPS_U32_ZERO;
    bool disabled_preserved = false;
    for (size_t index = INDEX_FIRST; index < ecs.sparse_sets[types.interactable_type].dense_count; index += INDEX_STEP) {
        const FpsInteractableComponent *component = (const FpsInteractableComponent *)ecs_world_get(&ecs, ecs.sparse_sets[types.interactable_type].dense_entities[index], types.interactable_type);
        if (component == NULL || component->role == FPS_INTERACTABLE_ROLE_DOOR) { continue; }
        if (component->role == FPS_INTERACTABLE_ROLE_GURNEY) { gurneys += FPS_U32_ONE; }
        if (component->role == FPS_INTERACTABLE_ROLE_FRIDGE) { fridges += FPS_U32_ONE; }
        if (component->persistent_id == TEST_JSON_PARITY_DISABLED_PID && !component->is_enabled) { disabled_preserved = true; }
    }
    TEST_CHECK_U32_EQ(context, gurneys, TEST_JSON_PARITY_EXPECTED_GURNEYS);
    TEST_CHECK_U32_EQ(context, fridges, TEST_JSON_PARITY_EXPECTED_FRIDGES);
    TEST_CHECK_TRUE(context, disabled_preserved);
    ecs_world_cleanup(&ecs);
    engine_result_ignore(allocator_free(context->allocator, bytes, byte_count));
    engine_result_ignore(vfs_context_destroy(&vfs));
}

void test_fps_scene_json_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_JSON_CASE_LOAD, test_json_load_and_editor_roundtrip },
        { TEST_FPS_SCENE_JSON_CASE_ERRORS, test_json_errors },
        { TEST_FPS_SCENE_JSON_CASE_TARGET, test_json_target_and_duplicate_ids },
        { TEST_FPS_SCENE_JSON_CASE_NESTED, test_json_nested_transform_and_fields },
        { TEST_FPS_SCENE_JSON_CASE_PARITY_FIXTURE, test_json_editor_native_parity_fixture }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_JSON_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
