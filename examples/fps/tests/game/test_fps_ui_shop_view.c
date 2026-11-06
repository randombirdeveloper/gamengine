#include "game/test_fps_ui_shop_view.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_shop.h"
#include "game/fps_ui_shop_view.h"
#include "game/test_fps_ui_shop_view_defs.h"

static bool overlaps(UiRect left, UiRect right)
{
    return left.x < right.x + right.width && left.x + left.width > right.x &&
        left.y < right.y + right.height && left.y + left.height > right.y;
}

static void test_layout(TestCaseContext *ctx)
{
    FpsUiMenu menu = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&menu, FPS_MENU_SCREEN_SHOP));
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_layout(NULL, FLOAT_ZERO, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_layout(&menu, FLOAT_ZERO, FLOAT_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    static const Vec2 sizes[] = TEST_SHOP_VIEW_SIZES;
    for (size_t size = INDEX_FIRST; size < sizeof(sizes) / sizeof(sizes[INDEX_FIRST]); size += INDEX_STEP) {
        TEST_CHECK_OK(ctx, fps_ui_menu_layout(&menu, sizes[size].x, sizes[size].y));
        for (uint32_t index = U32_ZERO; index < menu.item_count; index += U32_ONE) {
            UiRect rect = menu.items[index].rect;
            TEST_CHECK_TRUE(ctx, rect.width > FLOAT_ZERO && rect.height > FLOAT_ZERO);
            TEST_CHECK_TRUE(ctx, rect.x >= FLOAT_ZERO && rect.y >= FLOAT_ZERO);
            TEST_CHECK_TRUE(ctx, rect.x + rect.width <= sizes[size].x && rect.y + rect.height <= sizes[size].y);
            for (uint32_t other = index + U32_ONE; other < menu.item_count; other += U32_ONE) {
                TEST_CHECK_FALSE(ctx, overlaps(rect, menu.items[other].rect));
            }
            if (menu.items[index].action == FPS_MENU_ACTION_BACK) { continue; }
            float x = rect.x + rect.width * TEST_SHOP_VIEW_CENTER;
            float y = rect.y + rect.height * TEST_SHOP_VIEW_CENTER;
            FpsMenuAction action = FPS_MENU_ACTION_NONE;
            TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_down(&menu, x, y));
            TEST_CHECK_OK(ctx, fps_ui_menu_on_mouse_up(&menu, x, y, &action));
            TEST_CHECK_U32_EQ(ctx, (uint32_t)action, (uint32_t)menu.items[index].action);
        }
    }
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_navigate(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    menu.selected_index = I32_ZERO;
    TEST_CHECK_OK(ctx, fps_ui_menu_adjust_right(&menu));
    TEST_CHECK_TRUE(ctx, menu.selected_index > I32_ZERO);
    TEST_CHECK_OK(ctx, fps_ui_menu_adjust_left(&menu));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu.selected_index, U32_ZERO);
    UiWidgetTree tree = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, ui_widget_tree_init(&tree, ctx->allocator, NULL));
    RhiTextureHandle images[FPS_SHOP_ITEM_COUNT] = CORE_ZERO_INIT;
    for (uint32_t index = U32_ZERO; index < FPS_SHOP_ITEM_COUNT; index += U32_ONE) {
        images[index] = (RhiTextureHandle){index + U32_ONE, U32_ONE};
    }
    FpsUiMenuDrawContext context = {.shop_images = images};
    TEST_CHECK_OK(ctx, fps_ui_shop_view_build(&menu, &tree, &context));
    uint32_t image_count = U32_ZERO;
    for (uint32_t index = U32_ZERO; index < tree.widget_count; index += U32_ONE) {
        if (rhi_texture_handle_is_valid(tree.widgets[index].texture)) { image_count += U32_ONE; }
    }
    TEST_CHECK_U32_EQ(ctx, image_count, FPS_SHOP_ITEM_COUNT + U32_ONE);
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_build(NULL, &tree, &context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_build(&menu, NULL, &context), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_ui_shop_view_build(&menu, &tree, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, ui_widget_tree_cleanup(&tree));
}

void test_fps_ui_shop_view_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_SHOP_VIEW_LAYOUT, test_layout}};
    TestSuiteDesc suite = {TEST_SHOP_VIEW_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
