#include "integration/test_full_engine_runtime_loop.h"
#include <string.h>
#include "core/core_defs.h"
#include "core/engine_bootstrap.h"
#include "core/engine_subsystems.h"
#include "ecs/ecs_transform_system.h"
#include "framework/test_assertions.h"
#include "integration/test_full_engine_runtime_loop_defs.h"
#include "math/quat.h"
#include "math/transform3d.h"
#include "physics/common/physics_ecs_bridge.h"
#include "renderer/core/render_extract_system.h"
#include "renderer/passes_2d/sprite_batch_pass.h"
#include "renderer/passes_3d/forward_lit_pass.h"
#include "scene/scene_prefab_spawner.h"

static void test_full_engine_loop_600_frames_fn(TestCaseContext *ctx)
{
    EngineBootstrap bootstrap = {0};
    TEST_CHECK_OK(ctx, engine_bootstrap_init(&bootstrap, ctx->allocator, true));

    EngineSubsystems subsystems = {0};
    TEST_CHECK_OK(ctx, engine_subsystems_init(&subsystems, ctx->allocator, NULL));

    for (size_t i = TEST_FULL_LOOP_ZERO; i < TEST_FULL_LOOP_PREFAB_COUNT; i += TEST_FULL_LOOP_ONE) {
        PrefabSpawnDesc desc;
        memset(&desc, TEST_FULL_LOOP_MEMSET_ZERO, sizeof(PrefabSpawnDesc));
        desc.position = vec3_create((float)i * TEST_FULL_LOOP_POS_OFFSET, (float)i * TEST_FULL_LOOP_POS_OFFSET, (float)i * TEST_FULL_LOOP_POS_OFFSET);
        desc.rotation = quat_identity();
        desc.scale = vec3_one();
        desc.has_sprite = (i % TEST_FULL_LOOP_MOD_TWO == TEST_FULL_LOOP_ZERO);
        desc.sprite.visible = true;
        desc.has_mesh = (i % TEST_FULL_LOOP_MOD_TWO == TEST_FULL_LOOP_ONE);
        desc.mesh.visible = true;

        EntityId spawned_ent;
        TEST_CHECK_OK(ctx, scene_prefab_spawner_spawn(
            &subsystems.ecs,
            subsystems.transform_type,
            subsystems.sprite_type,
            subsystems.mesh_type,
            &desc,
            &spawned_ent));
        TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&subsystems.ecs, spawned_ent));
    }

    SpriteBatchPass pass2d = {0};
    pass2d.max_sprites = TEST_FULL_LOOP_PASS_CAPACITY;
    SpriteBatchItem sprite_items[TEST_FULL_LOOP_PASS_CAPACITY];
    pass2d.staged_items = sprite_items;

    ForwardLitPass pass3d = {0};

    for (size_t frame = TEST_FULL_LOOP_ZERO; frame < TEST_FULL_LOOP_FRAMES_600; frame += TEST_FULL_LOOP_ONE) {
        TEST_CHECK_OK(ctx, frame_arena_begin_frame(&subsystems.frame_arena));
        TEST_CHECK_OK(ctx, physics_ecs_bridge_step_2d(&subsystems.world2d, &subsystems.ecs, subsystems.transform_type, TEST_FULL_LOOP_DELTA_TIME_60FPS));
        TEST_CHECK_OK(ctx, physics_ecs_bridge_step_3d(&subsystems.world3d, &subsystems.ecs, subsystems.transform_type, TEST_FULL_LOOP_DELTA_TIME_60FPS));
        TEST_CHECK_OK(ctx, ecs_transform_system_update(&subsystems.ecs, subsystems.transform_type));

        pass2d.staged_count = TEST_FULL_LOOP_ZERO;
        TEST_CHECK_OK(ctx, render_extract_system_sprites(&subsystems.ecs, subsystems.transform_type, subsystems.sprite_type, &pass2d));
        TEST_CHECK_TRUE(ctx, pass2d.staged_count > TEST_FULL_LOOP_ZERO);

        pass3d.staged_mesh_count = TEST_FULL_LOOP_ZERO;
        TEST_CHECK_OK(ctx, render_extract_system_meshes(&subsystems.ecs, subsystems.transform_type, subsystems.mesh_type, &pass3d));
        TEST_CHECK_TRUE(ctx, pass3d.staged_mesh_count > TEST_FULL_LOOP_ZERO);
    }

    TEST_CHECK_OK(ctx, engine_subsystems_cleanup(&subsystems));
    TEST_CHECK_OK(ctx, engine_bootstrap_cleanup(&bootstrap));
}

static const TestCaseDesc k_loop_cases[] = {
    {TEST_FULL_LOOP_CASE_600_FRAMES, test_full_engine_loop_600_frames_fn}
};

void test_full_engine_runtime_loop_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_FULL_LOOP_SUITE_NAME;
    suite.cases = k_loop_cases;
    suite.case_count = sizeof(k_loop_cases) / sizeof(k_loop_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
