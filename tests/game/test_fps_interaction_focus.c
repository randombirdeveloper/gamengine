#include "game/test_fps_interaction_focus.h"
#include "game/test_fps_interaction_focus_defs.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_hud_texts_defs.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_player.h"
#include "game/fps_scene_bindings.h"
#include "i18n/i18n_context.h"
#include "input/input_action_map.h"
#include "platform/platform_defs.h"
#include "vfs/vfs_backend_mock.h"

static FpsHospitalPropInstance make_test_prop(uint32_t room, uint32_t model_kind, uint32_t role_id, Vec3 pos)
{
    FpsHospitalPropInstance inst = {0};
    inst.room_index = room;
    inst.model_kind = model_kind;
    inst.role_id = role_id;
    inst.position = pos;
    inst.scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    inst.dimensions = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    inst.generation = FPS_U32_ONE;
    return inst;
}

static void test_fps_interaction_focus_evaluate_and_los_bounds(TestCaseContext *context)
{
    FpsInteractionFocusConfig cfg = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_default_config(&cfg));

    FpsHospital hosp = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hosp));
    FpsPlayer player = {0};
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_FPS_FOCUS_PLAYER_X, FPS_F32_ZERO, TEST_FPS_FOCUS_PLAYER_Z)));
    player.yaw_degrees = TEST_FPS_FOCUS_YAW_NORTH;
    player.pitch_degrees = FPS_F32_ZERO;

    FpsInteractionFocus focus = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, focus.target_kind, (uint32_t)FPS_FOCUS_TARGET_DOOR);
    TEST_CHECK_U32_EQ(context, focus.target_index, FPS_U32_ZERO);
    TEST_CHECK_U32_EQ(context, focus.action_kind, (uint32_t)FPS_INTERACT_ACTION_DOOR_OPEN);
    TEST_CHECK_TRUE(context, focus.is_available);

    player.yaw_degrees = TEST_FPS_FOCUS_YAW_SOUTH;
    FpsInteractionFocus behind_focus = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &behind_focus));
    TEST_CHECK_FALSE(context, behind_focus.has_focus);

    player.yaw_degrees = TEST_FPS_FOCUS_YAW_NORTH;
    hosp.doors[FPS_U32_ZERO].is_locked = true;
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus));
    TEST_CHECK_TRUE(context, focus.has_focus);
    TEST_CHECK_U32_EQ(context, focus.action_kind, (uint32_t)FPS_INTERACT_ACTION_DOOR_LOCKED);
    TEST_CHECK_U32_EQ(context, focus.reason_code, (uint32_t)FPS_INTERACT_REASON_LOCKED);
    TEST_CHECK_FALSE(context, focus.is_available);
    hosp.doors[FPS_U32_ZERO].is_locked = false;

    uint32_t occluded_idx = hosp.prop_instance_count;
    hosp.prop_instances[occluded_idx] = make_test_prop(
        FPS_U32_ONE, FPS_HOSPITAL_PROP_FRIDGE, FPS_INTERACTABLE_ROLE_FRIDGE,
        vec3_create(TEST_FPS_FOCUS_PLAYER_X, FPS_F32_ZERO, TEST_FPS_FOCUS_BEHIND_DOOR_Z));
    hosp.prop_instance_count += FPS_U32_ONE;
    hosp.doors[FPS_U32_ZERO].is_despawned = false;
    hosp.doors[FPS_U32_ZERO].is_open = false;

    FpsInteractionFocus occ_focus = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &occ_focus));
    TEST_CHECK_U32_EQ(context, occ_focus.target_kind, (uint32_t)FPS_FOCUS_TARGET_DOOR);
}

static void test_fps_interaction_focus_hysteresis_linger_despawn(TestCaseContext *context)
{
    FpsInteractionFocusConfig cfg = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_default_config(&cfg));

    FpsHospital hosp = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hosp));
    hosp.doors[FPS_U32_ZERO].is_despawned = true;
    hosp.prop_instance_count = FPS_U32_TWO;
    hosp.prop_instances[FPS_U32_ZERO] = make_test_prop(
        FPS_U32_ZERO, FPS_HOSPITAL_PROP_FRIDGE, FPS_INTERACTABLE_ROLE_FRIDGE,
        vec3_create(TEST_FPS_FOCUS_PROP_LEFT_X, FPS_F32_ZERO, TEST_FPS_FOCUS_PROP_Z));
    hosp.prop_instances[FPS_U32_ONE] = make_test_prop(
        FPS_U32_ZERO, FPS_HOSPITAL_PROP_GURNEY, FPS_INTERACTABLE_ROLE_GURNEY,
        vec3_create(TEST_FPS_FOCUS_PROP_RIGHT_X, FPS_F32_ZERO, TEST_FPS_FOCUS_PROP_Z));

    FpsPlayer player = {0};
    TEST_CHECK_OK(context, fps_player_init(&player, vec3_create(TEST_FPS_FOCUS_PLAYER_X, FPS_F32_ZERO, TEST_FPS_FOCUS_PLAYER_Z)));
    player.yaw_degrees = TEST_FPS_FOCUS_YAW_SLIGHT_LEFT;

    FpsInteractionFocus f1 = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &f1));
    TEST_CHECK_TRUE(context, f1.has_focus);
    TEST_CHECK_U32_EQ(context, f1.target_kind, (uint32_t)FPS_FOCUS_TARGET_FRIDGE);

    player.yaw_degrees = TEST_FPS_FOCUS_YAW_RIGHT;
    FpsInteractionFocus f2 = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, &f1, TEST_FPS_FOCUS_DT_SMALL, &f2));
    TEST_CHECK_TRUE(context, f2.has_focus);
    TEST_CHECK_U32_EQ(context, f2.target_kind, (uint32_t)FPS_FOCUS_TARGET_GURNEY);

    hosp.prop_instances[FPS_U32_ONE].generation = TEST_FPS_FOCUS_GEN_NEXT;
    bool valid = true;
    TEST_CHECK_OK(context, fps_interaction_focus_revalidate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, &f2, &valid));
    TEST_CHECK_FALSE(context, valid);

    hosp.prop_instances[FPS_U32_ONE].generation = FPS_U32_ONE;
    hosp.prop_instances[FPS_U32_ONE].is_despawned = true;
    TEST_CHECK_OK(context, fps_interaction_focus_revalidate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, &f2, &valid));
    TEST_CHECK_FALSE(context, valid);

    hosp.prop_instances[FPS_U32_ONE].is_despawned = false;
    player.position.z = TEST_FPS_FOCUS_OUT_OF_REACH_Z;
    FpsInteractionFocus out_f = {0};
    TEST_CHECK_OK(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, &f2, TEST_FPS_FOCUS_DT_EXPIRE, &out_f));
    TEST_CHECK_FALSE(context, out_f.has_focus);
}

static void test_fps_interaction_focus_tooltip_rebind_and_locale(TestCaseContext *context)
{
    InputActionMap *map = NULL;
    TEST_CHECK_OK(context, input_action_map_create(context->allocator, &map));
    InputBinding e_bind = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_E, FPS_F32_ONE};
    StringId act_id = U32_ZERO;
    TEST_CHECK_OK(context, input_action_map_bind_action(map, string_view_from_cstr(FPS_INTERACT_ACTION_NAME), &e_bind, &act_id));

    VfsContext vfs = {0};
    VfsBackendMock *backend = NULL;
    I18nContext *i18n = NULL;
    TEST_CHECK_OK(context, vfs_context_create(context->allocator, &vfs));
    TEST_CHECK_OK(context, vfs_backend_mock_create(context->allocator, true, &backend));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_MANIFEST_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_HUD_MANIFEST, sizeof(TEST_FPS_HUD_MANIFEST) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_EN_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_FOCUS_EN_CAT, sizeof(TEST_FPS_FOCUS_EN_CAT) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_backend_mock_put_file(backend, string_view_from_cstr(TEST_FPS_HUD_TR_FILE),
        (ByteSpan){(const uint8_t *)TEST_FPS_FOCUS_TR_CAT, sizeof(TEST_FPS_FOCUS_TR_CAT) - INDEX_STEP}, U64_ZERO));
    TEST_CHECK_OK(context, vfs_context_mount(&vfs, string_view_from_cstr(TEST_FPS_HUD_SCHEME), I32_ZERO,
        vfs_backend_mock_as_backend(backend), true));
    TEST_CHECK_OK(context, i18n_context_create_from_vfs(context->allocator, &vfs, string_view_from_cstr(TEST_FPS_HUD_MANIFEST_URI),
        string_view_from_cstr(FPS_HUD_LOCALE_EN), &i18n));

    FpsInteractionFocus focus = {0};
    focus.has_focus = true;
    focus.target_kind = FPS_FOCUS_TARGET_DOOR;
    focus.action_kind = FPS_INTERACT_ACTION_DOOR_OPEN;
    focus.is_available = true;

    FpsInteractionTooltip tip = {0};
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, i18n, &tip));
    TEST_CHECK_TRUE(context, tip.is_visible);
    TEST_CHECK_TRUE(context, strcmp(tip.text, TEST_FPS_FOCUS_EXPECTED_EN_E) == I32_ZERO);

    InputBinding f_bind = {INPUT_BINDING_KEY, U32_ZERO, PLATFORM_SCANCODE_F, FPS_F32_ONE};
    TEST_CHECK_OK(context, input_action_map_rebind_action(map, string_view_from_cstr(FPS_INTERACT_ACTION_NAME), &f_bind));
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, i18n, &tip));
    TEST_CHECK_TRUE(context, strcmp(tip.text, TEST_FPS_FOCUS_EXPECTED_EN_F) == I32_ZERO);

    TEST_CHECK_OK(context, i18n_set_active_locale(i18n, string_view_from_cstr(FPS_HUD_LOCALE_TR)));
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, i18n, &tip));
    TEST_CHECK_TRUE(context, strcmp(tip.text, TEST_FPS_FOCUS_EXPECTED_TR_F) == I32_ZERO);

    focus.action_kind = FPS_INTERACT_ACTION_DOOR_LOCKED;
    focus.is_available = false;
    TEST_CHECK_OK(context, fps_interaction_tooltip_format(&focus, map, i18n, &tip));
    TEST_CHECK_FALSE(context, tip.is_available);
    TEST_CHECK_TRUE(context, strcmp(tip.text, TEST_FPS_FOCUS_EXPECTED_LOCKED_F) == I32_ZERO);

    TEST_CHECK_OK(context, i18n_context_destroy(i18n));
    TEST_CHECK_OK(context, vfs_context_destroy(&vfs));
    TEST_CHECK_OK(context, input_action_map_destroy(map));
}

static void test_fps_interaction_focus_invalid_args(TestCaseContext *context)
{
    FpsInteractionFocusConfig cfg = {0};
    FpsPlayer player = {0};
    FpsHospital hosp = {0};
    FpsInteractionFocus focus = {0};
    FpsInteractionTooltip tip = {0};
    bool valid = false;

    TEST_CHECK_RESULT(context, fps_interaction_focus_default_config(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_focus_evaluate(NULL, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_focus_evaluate(&cfg, NULL, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_focus_evaluate(&cfg, &player, NULL, NULL, FPS_U32_ZERO, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_focus_evaluate(&cfg, &player, &hosp, NULL, FPS_U32_ONE, false, UINT32_MAX, NULL, TEST_FPS_FOCUS_DT_SMALL, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_focus_revalidate(NULL, &player, &hosp, NULL, FPS_U32_ZERO, false, UINT32_MAX, &focus, &valid), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_tooltip_format(NULL, NULL, NULL, &tip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_interaction_tooltip_format(&focus, NULL, NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_interaction_focus_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_FOCUS_CASE_EVALUATE_AND_LOS, test_fps_interaction_focus_evaluate_and_los_bounds},
        {TEST_FPS_FOCUS_CASE_HYSTERESIS_LINGER_DESPAWN, test_fps_interaction_focus_hysteresis_linger_despawn},
        {TEST_FPS_FOCUS_CASE_TOOLTIP_REBIND_AND_LOCALE, test_fps_interaction_focus_tooltip_rebind_and_locale},
        {TEST_FPS_FOCUS_CASE_INVALID_ARGS, test_fps_interaction_focus_invalid_args}
    };
    TestSuiteDesc suite = {TEST_FPS_FOCUS_SUITE_NAME, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
