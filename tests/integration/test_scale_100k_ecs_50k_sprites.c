#include "integration/test_scale_100k_ecs_50k_sprites.h"
#include <string.h>
#include "ecs/ecs_world.h"
#include "framework/test_assertions.h"
#include "integration/test_scale_100k_ecs_50k_sprites_defs.h"
#include "math/transform3d.h"
#include "memory/frame_arena.h"
#include "physics/physics_2d/collider_2d_component.h"
#include "renderer/backend_mock_rhi/mock_rhi_device.h"
#include "renderer/passes_2d/sprite_batch_pass.h"
#include "scene/scene_defs.h"

static void test_scale_100k_ecs_50k_sprites_zero_frame_heap_fn(TestCaseContext *ctx)
{
    FrameArena frame_arena;
    TEST_CHECK_OK(ctx, frame_arena_create(ctx->allocator, TEST_SCALE_ARENA_CAPACITY, TEST_SCALE_ARENA_ALIGN, &frame_arena));

    EcsWorld world;
    TEST_CHECK_OK(ctx, ecs_world_init(&world, ctx->allocator, TEST_SCALE_ENTITY_COUNT));

    ComponentDescriptor tf_desc = {
        SCENE_COMPONENT_TRANSFORM3D_NAME, sizeof(Transform3D), _Alignof(Transform3D)
    };
    ComponentTypeId tf_id = TEST_SCALE_U32_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &tf_desc, &tf_id));

    ComponentDescriptor sprite_desc = {
        TEST_SCALE_COMP_SPRITE, sizeof(Sprite2DComponent), _Alignof(Sprite2DComponent)
    };
    ComponentTypeId sprite_id = TEST_SCALE_U32_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &sprite_desc, &sprite_id));

    ComponentDescriptor collider_desc = {
        TEST_SCALE_COMP_COLLIDER, sizeof(Collider2DComponent), _Alignof(Collider2DComponent)
    };
    ComponentTypeId collider_id = TEST_SCALE_U32_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &collider_desc, &collider_id));

    ComponentDescriptor body_desc = {
        TEST_SCALE_COMP_BODY, sizeof(RigidBody2DComponent), _Alignof(RigidBody2DComponent)
    };
    ComponentTypeId body_id = TEST_SCALE_U32_ZERO;
    TEST_CHECK_OK(ctx, ecs_world_register_component(&world, &body_desc, &body_id));

    Transform3D default_tf = transform3d_identity();

    Sprite2DComponent default_sprite;
    TEST_CHECK_OK(ctx, sprite_component_init(&default_sprite));
    TEST_CHECK_OK(ctx, sprite_component_set_size(&default_sprite, TEST_SCALE_SPRITE_W, TEST_SCALE_SPRITE_H));

    Collider2DComponent default_collider;
    TEST_CHECK_OK(ctx, collider_2d_create_box(&default_collider, vec2_create(TEST_SCALE_SPRITE_W, TEST_SCALE_SPRITE_H), TEST_SCALE_U32_ZERO, false));

    RigidBody2DComponent default_body;
    TEST_CHECK_OK(ctx, rigidbody_2d_init(&default_body, BODY_TYPE_2D_DYNAMIC, TEST_SCALE_FLOAT_ONE));

    for (uint32_t i = TEST_SCALE_U32_ZERO; i < TEST_SCALE_ENTITY_COUNT; ++i) {
        EntityId ent = {0};
        TEST_CHECK_OK(ctx, ecs_world_spawn(&world, &ent));
        TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, tf_id, &default_tf));

        if (i < TEST_SCALE_SPRITE_COUNT) {
            TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, sprite_id, &default_sprite));
        }
        if (i < TEST_SCALE_COLLIDER_COUNT) {
            TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, collider_id, &default_collider));
            TEST_CHECK_OK(ctx, ecs_world_attach(&world, ent, body_id, &default_body));
        }
    }

    TEST_CHECK_U32_EQ(ctx, (uint32_t)world.entity_pool.active_count, TEST_SCALE_ENTITY_COUNT);

    MockRhiDevice mock_dev;
    TEST_CHECK_OK(ctx, mock_rhi_device_init(&mock_dev, ctx->allocator));
    RhiDevice rhi_dev;
    mock_rhi_device_get_rhi_device(&mock_dev, &rhi_dev);

    SpriteBatchPassDesc pass_desc = {
        .pipeline = { .slot_index = TEST_SCALE_U32_ONE, .generation = TEST_SCALE_U32_ONE },
        .sampler = { .slot_index = TEST_SCALE_U32_ONE, .generation = TEST_SCALE_U32_ONE },
        .color_target = { .slot_index = TEST_SCALE_U32_ONE, .generation = TEST_SCALE_U32_ONE },
        .max_sprites = TEST_SCALE_BATCH_MAX
    };
    SpriteBatchPass batch_pass;
    TEST_CHECK_OK(ctx, sprite_batch_pass_init(&batch_pass, ctx->allocator, &rhi_dev, &pass_desc));

    uint64_t heap_allocs_before = tracking_allocator_total_alloc_calls(&ctx->tracking_allocator);

    for (uint32_t f = TEST_SCALE_U32_ZERO; f < TEST_SCALE_FRAME_COUNT; ++f) {
        TEST_CHECK_OK(ctx, frame_arena_begin_frame(&frame_arena));
        Allocator *frame_alloc = frame_arena_as_allocator(&frame_arena);

        void *scratch = NULL;
        TEST_CHECK_OK(ctx, allocator_alloc(frame_alloc, (size_t)TEST_SCALE_SCRATCH_BYTES, _Alignof(max_align_t), &scratch));
        TEST_CHECK_NOT_NULL(ctx, scratch);
        memset(scratch, (int)TEST_SCALE_U32_ZERO, (size_t)TEST_SCALE_SCRATCH_BYTES);

        for (uint32_t s = TEST_SCALE_U32_ZERO; s < TEST_SCALE_BATCH_MAX; ++s) {
            TEST_CHECK_OK(ctx, sprite_batch_pass_submit(&batch_pass, &default_sprite, &default_tf));
        }
        TEST_CHECK_OK(ctx, sprite_batch_pass_clear(&batch_pass));

        size_t used = frame_arena_used_bytes(&frame_arena);
        TEST_CHECK_TRUE(ctx, used <= (size_t)TEST_SCALE_ARENA_BUDGET);

        uint64_t current_heap_allocs = tracking_allocator_total_alloc_calls(&ctx->tracking_allocator);
        TEST_CHECK_U64_EQ(ctx, current_heap_allocs, heap_allocs_before);
    }

    TEST_CHECK_OK(ctx, sprite_batch_pass_cleanup(&batch_pass));
    TEST_CHECK_OK(ctx, mock_rhi_device_cleanup(&mock_dev));
    ecs_world_cleanup(&world);
    TEST_CHECK_OK(ctx, frame_arena_destroy(&frame_arena));
}

void test_scale_100k_ecs_50k_sprites_register_suite(TestRunner *runner)
{
    static const TestCaseDesc CASES[] = {
        { TEST_CASE_SCALE_STRESS, test_scale_100k_ecs_50k_sprites_zero_frame_heap_fn }
    };

    static const TestSuiteDesc SUITE = {
        .suite_name = TEST_SUITE_SCALE_STRESS,
        .cases = CASES,
        .case_count = sizeof(CASES) / sizeof(CASES[TEST_SCALE_U32_ZERO])
    };

    engine_result_ignore(test_runner_register_suite(runner, &SUITE));
}
