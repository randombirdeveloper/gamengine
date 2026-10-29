#include "editor/test_editor_item_palette.h"
#include <stdalign.h>
#include <string.h>
#include "editor/editor_item_palette.h"
#include "editor/test_editor_item_palette_defs.h"
#include "framework/test_assertions.h"
#include "math/transform3d.h"
#include "math/vec3.h"

static EngineResult setup_palette_world(
    Allocator *allocator,
    EcsWorld *world,
    ComponentTypeId *out_transform_id)
{
    EngineResult res = ecs_world_init(world, allocator, TEST_ITEM_PAL_CAP);
    if (res != ENGINE_RESULT_OK) {
        return res;
    }

    ComponentDescriptor t_desc = {
        .size = sizeof(Transform3D),
        .alignment = alignof(Transform3D)
    };
    res = ecs_world_register_component(world, &t_desc, out_transform_id);
    if (res != ENGINE_RESULT_OK) {
        ecs_world_cleanup(world);
        return res;
    }

    return ENGINE_RESULT_OK;
}

static void test_palette_init_and_entries(TestCaseContext *ctx)
{
    EditorItemPalette pal;
    EngineResult res = editor_item_palette_init(&pal);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_SIZE_EQ(ctx, editor_item_palette_get_count(&pal), ITEM_PALETTE_TOTAL_PRESETS);

    const EditorPaletteEntry *e0 = editor_item_palette_get_entry(&pal, TEST_ITEM_PAL_ZERO_SZ);
    TEST_CHECK_NOT_NULL(ctx, e0);
    TEST_CHECK_CSTR_EQ(ctx, e0->name, ITEM_NAME_PLAYER);
    TEST_CHECK_CSTR_EQ(ctx, e0->description, ITEM_DESC_PLAYER);

    const EditorPaletteEntry *e_oob = editor_item_palette_get_entry(&pal, TEST_ITEM_PAL_OUT_OF_BOUNDS);
    TEST_CHECK_NULL(ctx, e_oob);
}

static void test_palette_spawn_presets(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    EngineResult res = setup_palette_world(ctx->allocator, &world, &t_id);
    TEST_CHECK_OK(ctx, res);

    EditorItemPalette pal;
    TEST_CHECK_OK(ctx, editor_item_palette_init(&pal));

    EntityId player_ent = ENTITY_ID_INVALID;
    Vec3 pos = vec3_create(TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_ZERO);
    res = editor_item_palette_spawn(&pal, &world, t_id, 0U, ITEM_PRESET_PLAYER, pos, &player_ent);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, entity_id_is_valid(player_ent));
    TEST_CHECK_TRUE(ctx, ecs_world_is_alive(&world, player_ent));

    EntityId floor_ent = ENTITY_ID_INVALID;
    Vec3 f_pos = vec3_create(TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_FIVE);
    res = editor_item_palette_spawn(&pal, &world, t_id, 0U, ITEM_PRESET_DUNGEON_FLOOR, f_pos, &floor_ent);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_TRUE(ctx, entity_id_is_valid(floor_ent));

    const Transform3D *floor_t = (const Transform3D *)ecs_world_get(&world, floor_ent, t_id);
    TEST_CHECK_NOT_NULL(ctx, floor_t);
    TEST_CHECK_FLOAT_NEAR(ctx, floor_t->scale.x, ITEM_PAL_F_TEN, MATH_EPSILON_F32);

    ecs_world_cleanup(&world);
}

static void test_palette_invalid_arguments(TestCaseContext *ctx)
{
    EcsWorld world;
    ComponentTypeId t_id = 0U;
    EngineResult res = setup_palette_world(ctx->allocator, &world, &t_id);
    TEST_CHECK_OK(ctx, res);

    EditorItemPalette pal;
    TEST_CHECK_OK(ctx, editor_item_palette_init(&pal));

    EntityId ent = ENTITY_ID_INVALID;
    Vec3 pos = vec3_create(TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_ZERO, TEST_ITEM_PAL_F_ZERO);

    TEST_CHECK_RESULT(ctx, editor_item_palette_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_SIZE_EQ(ctx, editor_item_palette_get_count(NULL), TEST_ITEM_PAL_ZERO_SZ);
    TEST_CHECK_NULL(ctx, editor_item_palette_get_entry(NULL, TEST_ITEM_PAL_ZERO_SZ));
    TEST_CHECK_RESULT(ctx, editor_item_palette_spawn(&pal, NULL, t_id, 0U, ITEM_PRESET_PLAYER, pos, &ent), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, editor_item_palette_spawn(&pal, &world, t_id, 0U, ITEM_PRESET_PLAYER, pos, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    ecs_world_cleanup(&world);
}

static const TestCaseDesc PALETTE_TEST_CASES[] = {
    { TEST_CASE_ITEM_PAL_INIT, test_palette_init_and_entries },
    { TEST_CASE_ITEM_PAL_SPAWN, test_palette_spawn_presets },
    { TEST_CASE_ITEM_PAL_INVALID, test_palette_invalid_arguments }
};

void test_editor_item_palette_register_suite(TestRunner *runner)
{
    const TestSuiteDesc suite = {
        .suite_name = TEST_EDITOR_ITEM_PALETTE_SUITE_NAME,
        .cases = PALETTE_TEST_CASES,
        .case_count = (size_t)(sizeof(PALETTE_TEST_CASES) / sizeof(PALETTE_TEST_CASES[0]))
    };
    test_runner_register_suite(runner, &suite);
}
