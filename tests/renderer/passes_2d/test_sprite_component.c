#include "renderer/passes_2d/test_sprite_component.h"
#include "framework/test_assertions.h"
#include "math/math_defs.h"
#include "math/transform3d.h"
#include "renderer/passes_2d/sprite_component.h"
#include "renderer/passes_2d/test_sprite_component_defs.h"

static void test_sprite_comp_init_and_bounds(TestCaseContext *ctx)
{
    Sprite2DComponent comp = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&comp));
    TEST_CHECK_TRUE(ctx, comp.visible);
    TEST_CHECK_FALSE(ctx, comp.flip_x);
    TEST_CHECK_FALSE(ctx, comp.flip_y);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.size.x, SPRITE_DEFAULT_SIZE, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.size.y, SPRITE_DEFAULT_SIZE, MATH_EPSILON_F32);

    TEST_CHECK_OK(ctx, sprite_component_set_size(&comp, TEST_SPRITE_SIZE_W, TEST_SPRITE_SIZE_H));
    TEST_CHECK_FLOAT_NEAR(ctx, comp.size.x, TEST_SPRITE_SIZE_W, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, comp.size.y, TEST_SPRITE_SIZE_H, MATH_EPSILON_F32);

    Transform3D tf = transform3d_identity();
    tf.position = vec3_create(TEST_SPRITE_POS_X, TEST_SPRITE_POS_Y, TEST_SPRITE_POS_Z);

    AABB3 bounds = {0};
    TEST_CHECK_OK(ctx, sprite_component_compute_bounds(&comp, &tf, &bounds));

    float half_w = TEST_SPRITE_SIZE_W * SPRITE_FLOAT_HALF;
    float half_h = TEST_SPRITE_SIZE_H * SPRITE_FLOAT_HALF;
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.x, TEST_SPRITE_POS_X - half_w, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.x, TEST_SPRITE_POS_X + half_w, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.min.y, TEST_SPRITE_POS_Y - half_h, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, bounds.max.y, TEST_SPRITE_POS_Y + half_h, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, sprite_component_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, sprite_component_compute_bounds(NULL, &tf, &bounds), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_sprite_comp_vertices_and_flip(TestCaseContext *ctx)
{
    Sprite2DComponent comp = {0};
    TEST_CHECK_OK(ctx, sprite_component_init(&comp));
    TEST_CHECK_OK(ctx, sprite_component_set_region(&comp, TEST_SPRITE_UV_MIN_U, TEST_SPRITE_UV_MIN_V,
                                                   TEST_SPRITE_UV_MAX_U, TEST_SPRITE_UV_MAX_V));

    Transform3D tf = transform3d_identity();
    SpriteVertex2D verts[SPRITE_VERTICES_PER_QUAD];
    TEST_CHECK_OK(ctx, sprite_component_generate_vertices(&comp, &tf, verts));

    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_0].uv.x, TEST_SPRITE_UV_MIN_U, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_0].uv.y, TEST_SPRITE_UV_MIN_V, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_1].uv.x, TEST_SPRITE_UV_MAX_U, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_1].uv.y, TEST_SPRITE_UV_MIN_V, MATH_EPSILON_F32);

    comp.flip_x = true;
    TEST_CHECK_OK(ctx, sprite_component_generate_vertices(&comp, &tf, verts));
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_0].uv.x, TEST_SPRITE_UV_MAX_U, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_1].uv.x, TEST_SPRITE_UV_MIN_U, MATH_EPSILON_F32);

    comp.flip_y = true;
    TEST_CHECK_OK(ctx, sprite_component_generate_vertices(&comp, &tf, verts));
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_0].uv.y, TEST_SPRITE_UV_MAX_V, MATH_EPSILON_F32);
    TEST_CHECK_FLOAT_NEAR(ctx, verts[SPRITE_CORNER_2].uv.y, TEST_SPRITE_UV_MIN_V, MATH_EPSILON_F32);

    TEST_CHECK_RESULT(ctx, sprite_component_generate_vertices(NULL, &tf, verts),
                      ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc SPRITE_COMP_CASES[] = {
    { TEST_SPRITE_COMP_CASE_INIT_AND_BOUNDS, test_sprite_comp_init_and_bounds },
    { TEST_SPRITE_COMP_CASE_VERTICES_AND_FLIP, test_sprite_comp_vertices_and_flip }
};

void test_sprite_component_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {
        .suite_name = TEST_SPRITE_COMP_SUITE,
        .cases = SPRITE_COMP_CASES,
        .case_count = sizeof(SPRITE_COMP_CASES) / sizeof(SPRITE_COMP_CASES[0])
    };
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
