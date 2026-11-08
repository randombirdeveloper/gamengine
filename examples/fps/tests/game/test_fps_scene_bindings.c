#include "game/test_fps_scene_bindings.h"
#include <math.h>
#include "core/core_defs.h"
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_hospital_motion.h"
#include "game/fps_scene_bindings.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_scene_bindings_defs.h"
#include "math/transform3d.h"
#include "memory/failing_allocator.h"
#include "memory/tracking_allocator.h"
#include "scene/property_reflection.h"
#include "scene/scene_serializer.h"

static FpsHospital make_test_hospital(void)
{
    FpsHospital hospital = {0};
    engine_result_ignore(fps_hospital_init(&hospital));
    hospital.has_props = true;
    for (uint32_t k = FPS_U32_ZERO; k < FPS_HOSPITAL_PROP_KIND_COUNT; k += FPS_U32_ONE) {
        hospital.props[k].placement = vec4_create(
            TEST_SCENE_DEFAULT_PROP_OFFSET_X + (float)k * FPS_F32_TWO,
            TEST_SCENE_DEFAULT_PROP_OFFSET_Z, FPS_F32_ZERO, FPS_F32_ONE);
        hospital.props[k].dimensions = vec3_create(
            FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z);
    }
    return hospital;
}

static void register_transform_refl(PropertyReflectionRegistry *refl, ComponentTypeId tf_id)
{
    static const PropertyFieldDesc tf_fields[] = {
        { TEST_SCENE_FIELD_POSITION, PROPERTY_FIELD_VEC3, offsetof(Transform3D, position), sizeof(Vec3) },
        { TEST_SCENE_FIELD_ROTATION, PROPERTY_FIELD_QUAT, offsetof(Transform3D, rotation), sizeof(Quat) },
        { TEST_SCENE_FIELD_SCALE, PROPERTY_FIELD_VEC3, offsetof(Transform3D, scale), sizeof(Vec3) }
    };
    const ComponentReflectionDesc tf_desc = {
        FPS_COMP_NAME_TRANSFORM, TEST_SCENE_SCHEMA_VER, sizeof(Transform3D), _Alignof(Transform3D),
        tf_fields, sizeof(tf_fields) / sizeof(tf_fields[INDEX_FIRST])
    };
    engine_result_ignore(property_reflection_register(refl, tf_id, &tf_desc));
}

static void test_migrate_and_two_instances(TestCaseContext *context)
{
    EcsWorld ecs = {0};
    PropertyReflectionRegistry refl = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs, context->allocator, TEST_SCENE_ECS_CAPACITY));
    TEST_CHECK_OK(context, property_reflection_registry_init(&refl, context->allocator));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs, &refl, &types));
    TEST_CHECK_TRUE(context, types.is_registered);

    FpsHospital hospital = make_test_hospital();
    hospital.rooms[FPS_U32_ZERO].extents.y = TEST_SCENE_EXPANDED_ROOM_H;
    TEST_CHECK_OK(context, fps_scene_bindings_populate_defaults(&ecs, &types, &hospital));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].leaf_dimensions.y, TEST_SCENE_EXPANDED_ROOM_H, TEST_SCENE_EPSILON);
    TEST_CHECK_TRUE(context, hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked);
    TEST_CHECK_U32_EQ(context, hospital.prop_instance_count, FPS_HOSPITAL_ROOM_COUNT * FPS_HOSPITAL_PROP_KIND_COUNT);

    EntityId second_gurney = {0};
    TEST_CHECK_OK(context, ecs_world_spawn(&ecs, &second_gurney));
    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(TEST_SCENE_SECOND_GURNEY_X, FPS_F32_ZERO, TEST_SCENE_SECOND_GURNEY_Z);
    FpsInteractableComponent ic = {
        FPS_PERSISTENT_ID_PROP_BASE + FPS_HOSPITAL_PROP_INSTANCE_CAPACITY,
        FPS_INTERACTABLE_ROLE_GURNEY, FPS_INTERACT_PROFILE_HOSPITAL_GURNEY,
        FPS_INTERACT_ASSET_GURNEY, FPS_INTERACT_SOCKET_GURNEY_LYING, FPS_INTERACT_SOCKET_GURNEY_EXIT_LEFT,
        FPS_U32_ZERO, FPS_INTERACT_DEFAULT_REACH,
        vec3_create(FPS_GURNEY_DEFAULT_DIM_X, FPS_GURNEY_DEFAULT_DIM_Y, FPS_GURNEY_DEFAULT_DIM_Z), true
    };
    TEST_CHECK_OK(context, ecs_world_attach(&ecs, second_gurney, types.transform_type, &tf));
    TEST_CHECK_OK(context, ecs_world_attach(&ecs, second_gurney, types.interactable_type, &ic));
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs, &types, &hospital));

    FpsSurfaceList room0 = {0};
    TEST_CHECK_OK(context, fps_surface_query_room(&hospital, FPS_U32_ZERO, &room0));
    uint32_t gurney_surfaces = FPS_U32_ZERO;
    for (size_t i = INDEX_FIRST; i < room0.count; i += INDEX_STEP) {
        if (room0.entries[i].kind == FPS_SURFACE_PROP && room0.entries[i].model_kind == FPS_HOSPITAL_PROP_GURNEY) {
            gurney_surfaces += FPS_U32_ONE;
        }
    }
    TEST_CHECK_U32_EQ(context, gurney_surfaces, FPS_U32_TWO);

    TEST_CHECK_OK(context, property_reflection_registry_shutdown(&refl));
    ecs_world_cleanup(&ecs);
}

static void test_roundtrip_and_editor_move(TestCaseContext *context)
{
    EcsWorld ecs_src = {0};
    PropertyReflectionRegistry refl = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs_src, context->allocator, TEST_SCENE_ECS_CAPACITY));
    TEST_CHECK_OK(context, property_reflection_registry_init(&refl, context->allocator));
    FpsSceneComponentTypes types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs_src, &refl, &types));
    register_transform_refl(&refl, types.transform_type);

    FpsHospital hospital = make_test_hospital();
    TEST_CHECK_OK(context, fps_scene_bindings_populate_defaults(&ecs_src, &types, &hospital));

    void *buf = NULL;
    size_t sz = SIZE_ZERO;
    SceneSerializeOptions opts = { TEST_SCENE_NAME, TEST_SCENE_SCHEMA_VER };
    TEST_CHECK_OK(context, scene_serializer_save_to_buffer(&ecs_src, &refl, &opts, context->allocator, &buf, &sz));

    EcsWorld ecs_dst = {0};
    TEST_CHECK_OK(context, ecs_world_init(&ecs_dst, context->allocator, TEST_SCENE_ECS_CAPACITY));
    FpsSceneComponentTypes dst_types = {0};
    TEST_CHECK_OK(context, fps_scene_bindings_register(&ecs_dst, NULL, &dst_types));
    TEST_CHECK_OK(context, scene_serializer_load_from_buffer(&ecs_dst, &refl, buf, sz, context->allocator));
    TEST_CHECK_OK(context, allocator_free(context->allocator, buf, sz));

    const EcsSparseSet *set = &ecs_dst.sparse_sets[dst_types.interactable_type];
    for (size_t i = INDEX_FIRST; i < set->dense_count; i += INDEX_STEP) {
        EntityId id = set->dense_entities[i];
        const FpsInteractableComponent *ic = (const FpsInteractableComponent *)ecs_world_get(&ecs_dst, id, dst_types.interactable_type);
        Transform3D *tf = (Transform3D *)ecs_world_get_mut(&ecs_dst, id, dst_types.transform_type);
        if (ic != NULL && tf != NULL && ic->role == FPS_INTERACTABLE_ROLE_GURNEY && ic->room_index == FPS_U32_ZERO) {
            tf->position = vec3_create(TEST_SCENE_MOVED_GURNEY_X, FPS_F32_ZERO, TEST_SCENE_MOVED_GURNEY_Z);
        } else if (ic != NULL && tf != NULL && ic->role == FPS_INTERACTABLE_ROLE_DOOR && ic->persistent_id == FPS_PERSISTENT_ID_DOOR_BASE) {
            tf->position = vec3_create(TEST_SCENE_MOVED_DOOR_X, FPS_F32_ZERO, TEST_SCENE_MOVED_DOOR_Z);
        }
    }
    TEST_CHECK_OK(context, fps_scene_bindings_apply_to_hospital(&ecs_dst, &dst_types, &hospital));
    TEST_CHECK_FLOAT_NEAR(context, hospital.doors[FPS_U32_ZERO].position.x, TEST_SCENE_MOVED_DOOR_X, TEST_SCENE_EPSILON);

    Ray3 ray_new = ray3_create(vec3_create(TEST_SCENE_MOVED_GURNEY_X, TEST_SCENE_RAY_Y, TEST_SCENE_RAY_ORIGIN_Z), vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ONE));
    FpsSurfaceHit hit_new = {0};
    TEST_CHECK_OK(context, fps_surface_query_ray(&hospital, ray_new, TEST_SCENE_RAY_MAX, &hit_new));
    TEST_CHECK_TRUE(context, hit_new.hit);
    TEST_CHECK_U32_EQ(context, (uint32_t)hit_new.surface.kind, (uint32_t)FPS_SURFACE_PROP);

    Vec3 resolved = {0};
    Vec3 start = vec3_create(TEST_SCENE_MOVED_GURNEY_X, FPS_F32_ZERO, TEST_SCENE_RAY_ORIGIN_Z);
    Vec3 target = vec3_create(TEST_SCENE_MOVED_GURNEY_X, FPS_F32_ZERO, TEST_SCENE_MOVED_GURNEY_Z);
    TEST_CHECK_OK(context, fps_hospital_resolve_movement(&hospital, start, target, TEST_SCENE_PLAYER_RADIUS, &resolved));
    TEST_CHECK_TRUE(context, resolved.z < TEST_SCENE_MOVED_GURNEY_Z);

    TEST_CHECK_OK(context, property_reflection_registry_shutdown(&refl));
    ecs_world_cleanup(&ecs_dst);
    ecs_world_cleanup(&ecs_src);
}

static void test_guards_and_oom(TestCaseContext *context)
{
    TEST_CHECK_RESULT(context, fps_scene_bindings_validate_interactable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsInteractableComponent valid = {
        FPS_PERSISTENT_ID_DOOR_BASE, FPS_INTERACTABLE_ROLE_DOOR, FPS_INTERACT_PROFILE_HOSPITAL_DOOR,
        FPS_INTERACT_ASSET_DOOR, FPS_INTERACT_SOCKET_DOOR_HANDLE, FPS_INTERACT_SOCKET_NONE,
        FPS_U32_ZERO, FPS_INTERACT_DEFAULT_REACH,
        vec3_create(FPS_DOOR_DEFAULT_WIDTH, FPS_DOOR_DEFAULT_HEIGHT, FPS_DOOR_DEFAULT_THICK), true
    };
    TEST_CHECK_OK(context, fps_scene_bindings_validate_interactable(&valid));

    FpsInteractableComponent bad_prof = valid;
    bad_prof.profile_id = FPS_INTERACT_PROFILE_COUNT;
    TEST_CHECK_RESULT(context, fps_scene_bindings_validate_interactable(&bad_prof), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);

    FpsInteractableComponent bad_asset = valid;
    bad_asset.asset_id = FPS_INTERACT_ASSET_NONE;
    TEST_CHECK_RESULT(context, fps_scene_bindings_validate_interactable(&bad_asset), ENGINE_RESULT_ERR_NOT_FOUND);

    for (size_t fail_at = SIZE_ONE; fail_at <= TEST_SCENE_OOM_MAX_ITER; fail_at += SIZE_ONE) {
        TrackingAllocator tracking = {0};
        FailingAllocator failing = {0};
        Allocator *track_alloc = NULL;
        Allocator *fail_alloc = NULL;
        TEST_CHECK_OK(context, tracking_allocator_init(&tracking, context->allocator, &track_alloc));
        TEST_CHECK_OK(context, failing_allocator_init(&failing, track_alloc, (uint64_t)fail_at, true, &fail_alloc));

        EcsWorld ecs = {0};
        EngineResult r = ecs_world_init(&ecs, fail_alloc, TEST_SCENE_ECS_CAPACITY);
        if (r == ENGINE_RESULT_OK) {
            FpsSceneComponentTypes types = {0};
            r = fps_scene_bindings_register(&ecs, NULL, &types);
            if (r == ENGINE_RESULT_OK) {
                FpsHospital hospital = make_test_hospital();
                r = fps_scene_bindings_populate_defaults(&ecs, &types, &hospital);
            }
            ecs_world_cleanup(&ecs);
        }
        TEST_CHECK_SIZE_EQ(context, tracking.stats.active_allocated_bytes, SIZE_ZERO);
        if (r == ENGINE_RESULT_OK) { break; }
    }
}

void test_fps_scene_bindings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_SCENE_CASE_MIGRATE, test_migrate_and_two_instances },
        { TEST_FPS_SCENE_CASE_ROUNDTRIP, test_roundtrip_and_editor_move },
        { TEST_FPS_SCENE_CASE_GUARDS, test_guards_and_oom }
    };
    TestSuiteDesc suite = { TEST_FPS_SCENE_BINDINGS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST]) };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
