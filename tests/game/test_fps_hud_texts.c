#include "game/test_fps_hud_texts.h"
#include "fixtures/fixture_fps_game.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_hud_texts.h"
#include "game/fps_game_events.h"
#include "game/fps_game_module_types.h"
#include "game/test_fps_hud_texts_defs.h"
#include "platform/platform_defs.h"
#include "vfs/vfs_backend_mock.h"
#include "core/core_defs.h"

static void test_locales(TestCaseContext *context)
{
    VfsContext vfs = {0};
    VfsBackendMock *backend = NULL;
    I18nContext *i18n = NULL;
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, true, &backend));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_MANIFEST_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_HUD_MANIFEST, sizeof(TEST_FPS_HUD_MANIFEST) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_EN_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_HUD_EN, sizeof(TEST_FPS_HUD_EN) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_TR_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_HUD_TR, sizeof(TEST_FPS_HUD_TR) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_HUD_SCHEME), I32_ZERO,
        vfs_backend_mock_as_backend(backend), true));
    TEST_CHECK_OK(context, i18n_context_create_from_vfs(context->allocator, &vfs, string_view_from_cstr(TEST_FPS_HUD_MANIFEST_URI),
        string_view_from_cstr(FPS_HUD_LOCALE_EN), &i18n));
    FpsHudTexts texts = {0};
    TEST_CHECK_OK(context, fps_hud_texts_refresh(i18n, &texts));
    TEST_CHECK_TRUE(context, strcmp(fps_hud_text(&texts, FPS_HUD_HP), TEST_FPS_HUD_HP_EN) == I32_ZERO);
    TEST_CHECK_OK(context, i18n_set_active_locale(i18n, string_view_from_cstr(FPS_HUD_LOCALE_TR)));
    TEST_CHECK_OK(context, fps_hud_texts_refresh(i18n, &texts));
    TEST_CHECK_TRUE(context, strcmp(fps_hud_text(&texts, FPS_HUD_HP), TEST_FPS_HUD_HP_TR) == I32_ZERO);
    TEST_CHECK_TRUE(context, strcmp(fps_hud_text(&texts, FPS_HUD_KNIFE), TEST_FPS_HUD_KNIFE_TR) == I32_ZERO);
    TEST_CHECK_TRUE(context, strcmp(fps_hud_text(&texts, FPS_HUD_ACT_GRENADE), TEST_FPS_HUD_GRENADE_TR) == I32_ZERO);
    TEST_CHECK_OK(context, fps_hud_texts_refresh(i18n, &texts));
    TEST_CHECK_TRUE(context, fps_hud_text(NULL, FPS_HUD_HP) == NULL);
    TEST_CHECK_TRUE(context, fps_hud_text(&texts, FPS_HUD_TEXT_COUNT) == NULL);
    TEST_CHECK_RESULT(context, fps_hud_texts_refresh(NULL, &texts), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_hud_texts_refresh(i18n, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    FpsGameModule *module = NULL;
    GameModuleDesc desc = {0};
    TEST_CHECK_OK(context, fixture_fps_module_create(context->allocator, NULL, NULL, &module));
    fps_game_module_set_i18n(module, i18n);
    TEST_CHECK_OK(context, fps_game_module_get_desc(module, &desc));
    TEST_CHECK_OK(context, desc.vtable.init(desc.user_data));
    fps_game_module_get_game(module)->is_paused = true;
    fps_game_module_handle_key_down(module, PLATFORM_SCANCODE_F10);
    TEST_CHECK_TRUE(context, strcmp(fps_hud_text(&module->hud_texts, FPS_HUD_HP), TEST_FPS_HUD_HP_EN) == I32_ZERO);
    TEST_CHECK_OK(context, fps_game_module_destroy(module));
    TEST_CHECK_OK(context, i18n_context_destroy(i18n));
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
}

void test_fps_hud_texts_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_HUD_TEXTS_CASE, test_locales}};
    TestSuiteDesc suite = {TEST_FPS_HUD_TEXTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
