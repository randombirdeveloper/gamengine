#include "game/test_fps_input_settings.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "fixtures/fixture_fps_game.h"
#include "game/fps_control_bindings.h"
#include "game/fps_game_module_types.h"
#include "game/fps_gpu_view_types.h"
#include "game/fps_input.h"
#include "game/fps_input_settings.h"
#include "game/fps_settings_store.h"
#include "game/fps_ui_renderer.h"
#include "game/test_fps_input_defs.h"
#include "game/test_fps_input_settings_defs.h"
#include "input/input_binding_loader.h"
#include "memory/memory_defs.h"
#include "vfs/vfs_backend_mock.h"

static void create_fixture(TestCaseContext *ctx, FpsGameModule *module, PlatformWindow *window)
{
    module->allocator = ctx->allocator;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &module->game));
    module->game->is_paused = true;
    module->input_initialized = true;
    module->window = window;
    window->config.width = TEST_INPUT_SETTINGS_WIDTH;
    window->config.height = TEST_INPUT_SETTINGS_HEIGHT;
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, sizeof(FpsGpuView), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&module->gpu_view));
    TEST_CHECK_OK(ctx, allocator_alloc_zeroed(ctx->allocator, sizeof(FpsUiRenderer), MEMORY_PTR_ALIGNMENT_BYTES, (void **)&module->gpu_view->ui_renderer));
    TEST_CHECK_OK(ctx, input_manager_create(ctx->allocator, NULL, string_view_empty(), &module->input_mgr));
    FpsUiRenderer *renderer = module->gpu_view->ui_renderer;
    renderer->canvas_width = TEST_INPUT_SETTINGS_CANVAS_WIDTH;
    renderer->canvas_height = TEST_INPUT_SETTINGS_CANVAS_HEIGHT;
    TEST_CHECK_OK(ctx, fps_ui_menu_init(&renderer->menu));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&renderer->menu, FPS_MENU_SCREEN_LANDING));
    TEST_CHECK_OK(ctx, fps_ui_menu_layout(&renderer->menu, renderer->canvas_width, renderer->canvas_height));
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(&renderer->menu, FPS_MENU_SCREEN_SETTINGS));
}

static void destroy_fixture(TestCaseContext *ctx, FpsGameModule *module)
{
    TEST_CHECK_OK(ctx, fps_game_destroy(module->game));
    TEST_CHECK_OK(ctx, input_manager_destroy(module->input_mgr));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, module->gpu_view->ui_renderer, sizeof(FpsUiRenderer)));
    TEST_CHECK_OK(ctx, allocator_free(ctx->allocator, module->gpu_view, sizeof(FpsGpuView)));
}

static void press_key(FpsGameModule *module, PlatformScancode key)
{
    InputDeviceState *device = input_manager_device_state(module->input_mgr);
    input_device_state_clear_all(device);
    device->pressed_keys[key] = BYTE_ONE;
}

static void click_rect(FpsGameModule *module, const UiRect *rect)
{
    InputDeviceState *device = input_manager_device_state(module->input_mgr);
    input_device_state_clear_all(device);
    device->mouse_x = (rect->x + TEST_INPUT_SETTINGS_OFFSET) * TEST_INPUT_SETTINGS_SCALE;
    device->mouse_y = (rect->y + TEST_INPUT_SETTINGS_OFFSET) * TEST_INPUT_SETTINGS_SCALE;
    device->pressed_mouse_buttons[PLATFORM_MOUSE_BUTTON_LEFT] = BYTE_ONE;
}

static void test_navigation(TestCaseContext *ctx)
{
    FpsGameModule module = CORE_ZERO_INIT;
    PlatformWindow window = CORE_ZERO_INIT;
    TEST_CHECK_RESULT(ctx, fps_input_settings_process(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_input_settings_process(&module), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    create_fixture(ctx, &module, &window);
    FpsUiMenu *menu = &module.gpu_view->ui_renderer->menu;
    FpsUiSettingsView *view = &menu->settings_view;
    for (uint32_t tab = U32_ZERO; tab < FPS_SETTINGS_TAB_COUNT; tab += U32_ONE) {
        click_rect(&module, &view->tab_rects[tab]);
        TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
        TEST_CHECK_U32_EQ(ctx, (uint32_t)view->active_tab, tab);
    }
    press_key(&module, PLATFORM_SCANCODE_TAB);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view->active_tab, (uint32_t)FPS_SETTINGS_TAB_GENERAL);
    press_key(&module, PLATFORM_SCANCODE_TAB);
    input_manager_device_state(module.input_mgr)->current_keys[PLATFORM_SCANCODE_LSHIFT] = BYTE_ONE;
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)view->active_tab, (uint32_t)FPS_SETTINGS_TAB_CONTROLS);
    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(view, FPS_SETTINGS_TAB_GENERAL));
    press_key(&module, PLATFORM_SCANCODE_DOWN);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_U32_EQ(ctx, view->selected_row, U32_ONE);
    click_rect(&module, &view->row_rects[U32_ZERO]);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_TRUE(ctx, view->is_dirty);
    press_key(&module, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_TRUE(ctx, module.game->is_paused);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_LANDING);
    TEST_CHECK_FALSE(ctx, view->is_dirty);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(menu, FPS_MENU_SCREEN_SETTINGS));
    click_rect(&module, &view->back_btn_rect);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_LANDING);
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(menu, FPS_MENU_SCREEN_SAVE_SLOTS));
    press_key(&module, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_LANDING);
    TEST_CHECK_TRUE(ctx, module.game->is_paused);
    destroy_fixture(ctx, &module);
}

static void test_apply_and_capture(TestCaseContext *ctx)
{
    FpsGameModule module = CORE_ZERO_INIT;
    PlatformWindow window = CORE_ZERO_INIT;
    create_fixture(ctx, &module, &window);
    FpsUiSettingsView *view = &module.gpu_view->ui_renderer->menu.settings_view;
    TEST_CHECK_OK(ctx, input_binding_loader_load_text(input_manager_action_map(module.input_mgr), string_view_from_cstr(TEST_FPS_INPUT_BINDINGS)));
    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(view, FPS_SETTINGS_TAB_CONTROLS));
    click_rect(&module, &view->row_rects[U32_ZERO]);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_TRUE(ctx, view->is_rebinding);
    press_key(&module, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FALSE(ctx, view->is_rebinding);
    click_rect(&module, &view->row_rects[U32_ZERO]);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    input_device_state_clear_all(input_manager_device_state(module.input_mgr));
    input_manager_device_state(module.input_mgr)->pressed_mouse_buttons[PLATFORM_MOUSE_BUTTON_RIGHT] = BYTE_ONE;
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FALSE(ctx, view->is_rebinding);
    TEST_CHECK_TRUE(ctx, view->is_dirty);
    click_rect(&module, &view->apply_btn_rect);
    TEST_CHECK_RESULT(ctx, fps_input_settings_process(&module), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_TRUE(ctx, view->is_dirty);
    VfsContext vfs = CORE_ZERO_INIT;
    VfsBackendMock *mock = NULL;
    TEST_CHECK_OK(ctx, vfs_context_create(ctx->allocator, &vfs));
    TEST_CHECK_OK(ctx, vfs_backend_mock_create(ctx->allocator, false, &mock));
    TEST_CHECK_OK(ctx, vfs_context_mount(&vfs, string_view_from_cstr(TEST_INPUT_SETTINGS_USER), I32_ZERO, vfs_backend_mock_as_backend(mock), true));
    module.vfs = &vfs;
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FALSE(ctx, view->is_dirty);
    FpsSettings saved = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, fps_settings_store_load(&saved, &vfs, ctx->allocator));
    TEST_CHECK_U32_EQ(ctx, saved.graphics.width, view->current_settings.graphics.width);
    TEST_CHECK_OK(ctx, vfs_context_destroy(&vfs));
    destroy_fixture(ctx, &module);
}

static void test_shop(TestCaseContext *ctx)
{
    FpsGameModule module = CORE_ZERO_INIT;
    PlatformWindow window = CORE_ZERO_INIT;
    create_fixture(ctx, &module, &window);
    InputActionMap *map = input_manager_action_map(module.input_mgr);
    TEST_CHECK_OK(ctx, input_binding_loader_load_text(map, string_view_from_cstr(TEST_FPS_INPUT_BINDINGS)));
    InputActionDesc action = CORE_ZERO_INIT;
    TEST_CHECK_OK(ctx, input_action_map_find_action(map, string_view_from_cstr(TEST_INPUT_SETTINGS_SHOP_NAME), &action));
    module.input_actions[FPS_INPUT_SHOP] = action.action_id;
    TEST_CHECK_OK(ctx, input_action_map_find_action(map, string_view_from_cstr(TEST_INPUT_SETTINGS_PAUSE_NAME), &action));
    module.input_actions[FPS_INPUT_PAUSE] = action.action_id;
    FpsUiMenu *menu = &module.gpu_view->ui_renderer->menu;
    TEST_CHECK_OK(ctx, fps_ui_menu_set_screen(menu, FPS_MENU_SCREEN_NONE));
    module.game->is_paused = false;
    press_key(&module, PLATFORM_SCANCODE_B);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_SHOP);
    TEST_CHECK_TRUE(ctx, module.game->is_paused);
    press_key(&module, PLATFORM_SCANCODE_ESCAPE);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_NONE);
    TEST_CHECK_FALSE(ctx, module.game->is_paused);
    press_key(&module, PLATFORM_SCANCODE_B);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    menu->selected_index = (int32_t)(menu->item_count - U32_ONE);
    press_key(&module, PLATFORM_SCANCODE_RETURN);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_NONE);
    TEST_CHECK_FALSE(ctx, module.game->is_paused);
    InputBinding binding = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_P, INPUT_AXIS_MAX};
    TEST_CHECK_OK(ctx, fps_control_bindings_rebind(map, FPS_INPUT_SHOP, &binding));
    press_key(&module, PLATFORM_SCANCODE_B);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_NONE);
    press_key(&module, PLATFORM_SCANCODE_P);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_U32_EQ(ctx, (uint32_t)menu->active_screen, (uint32_t)FPS_MENU_SCREEN_SHOP);
    press_key(&module, PLATFORM_SCANCODE_P);
    TEST_CHECK_OK(ctx, fps_input_application(&module));
    TEST_CHECK_FALSE(ctx, module.game->is_paused);
    destroy_fixture(ctx, &module);
}

static void test_slider(TestCaseContext *ctx)
{
    FpsGameModule module = CORE_ZERO_INIT;
    PlatformWindow window = CORE_ZERO_INIT;
    create_fixture(ctx, &module, &window);
    FpsUiSettingsView *view = &module.gpu_view->ui_renderer->menu.settings_view;
    TEST_CHECK_OK(ctx, fps_ui_settings_view_set_tab(view, FPS_SETTINGS_TAB_AUDIO));
    InputDeviceState *device = input_manager_device_state(module.input_mgr);
    UiRect rect = view->row_rects[U32_ZERO];
    float start = rect.x + rect.width - rect.width * FPS_SETTINGS_COLUMN_VALUE_WIDTH - FPS_SETTINGS_ROW_TEXT_INSET;
    float width = rect.width * FPS_SETTINGS_COLUMN_VALUE_WIDTH * FPS_SETTINGS_SLIDER_SPAN;
    device->mouse_x = (start + width * TEST_INPUT_SETTINGS_HALF) * TEST_INPUT_SETTINGS_SCALE;
    device->mouse_y = (rect.y + rect.height * TEST_INPUT_SETTINGS_HALF) * TEST_INPUT_SETTINGS_SCALE;
    device->pressed_mouse_buttons[PLATFORM_MOUSE_BUTTON_LEFT] = BYTE_ONE;
    device->current_mouse_buttons[PLATFORM_MOUSE_BUTTON_LEFT] = BYTE_ONE;
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FLOAT_NEAR(ctx, view->draft_settings.audio.master_volume, TEST_INPUT_SETTINGS_HALF, TEST_INPUT_SETTINGS_EPSILON);
    input_manager_consume_step(module.input_mgr);
    device->mouse_x = (start + width * TEST_INPUT_SETTINGS_SCALE) * TEST_INPUT_SETTINGS_SCALE;
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FLOAT_NEAR(ctx, view->draft_settings.audio.master_volume, FPS_MENU_F32_ONE, TEST_INPUT_SETTINGS_EPSILON);
    input_device_state_clear_all(device);
    TEST_CHECK_OK(ctx, fps_input_settings_process(&module));
    TEST_CHECK_FALSE(ctx, view->is_dragging_slider);
    destroy_fixture(ctx, &module);
}

void test_fps_input_settings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_INPUT_SETTINGS_NAV, test_navigation},
        {TEST_INPUT_SETTINGS_APPLY, test_apply_and_capture},
        {TEST_INPUT_SETTINGS_SHOP, test_shop},
        {TEST_INPUT_SETTINGS_SLIDER, test_slider}
    };
    TestSuiteDesc suite = {TEST_INPUT_SETTINGS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
