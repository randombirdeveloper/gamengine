#include "game/test_fps_equipment.h"
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_equipment.h"
#include "game/test_fps_equipment_defs.h"

static void test_fps_equipment_init_case(TestCaseContext *ctx)
{
    FpsEquipment equip;
    TEST_CHECK_OK(ctx, fps_equipment_init(&equip));

    uint32_t total = 0U;
    TEST_CHECK_OK(ctx, fps_equipment_get_total_defense(&equip, &total));
    uint32_t expected = FPS_HELMET_DEFENSE + FPS_JACKET_DEFENSE + FPS_JEANS_DEFENSE + FPS_BOOTS_DEFENSE + FPS_GLOVES_DEFENSE;
    TEST_CHECK_U32_EQ(ctx, total, expected);
}

static void test_fps_equipment_toggle_case(TestCaseContext *ctx)
{
    FpsEquipment equip;
    TEST_CHECK_OK(ctx, fps_equipment_init(&equip));

    bool is_eq = false;
    TEST_CHECK_OK(ctx, fps_equipment_is_slot_equipped(&equip, FPS_EQUIP_HELMET, &is_eq));
    TEST_CHECK_TRUE(ctx, is_eq);

    uint32_t ev = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_equipment_toggle_slot(&equip, FPS_EQUIP_HELMET, &ev));
    TEST_CHECK_U32_EQ(ctx, ev, FPS_AUDIO_EVENT_EQUIP);

    TEST_CHECK_OK(ctx, fps_equipment_is_slot_equipped(&equip, FPS_EQUIP_HELMET, &is_eq));
    TEST_CHECK_FALSE(ctx, is_eq);

    uint32_t total = 0U;
    TEST_CHECK_OK(ctx, fps_equipment_get_total_defense(&equip, &total));
    uint32_t expected = FPS_JACKET_DEFENSE + FPS_JEANS_DEFENSE + FPS_BOOTS_DEFENSE + FPS_GLOVES_DEFENSE;
    TEST_CHECK_U32_EQ(ctx, total, expected);
}

static void test_fps_equipment_meshes_case(TestCaseContext *ctx)
{
    FpsEquipment equip;
    TEST_CHECK_OK(ctx, fps_equipment_init(&equip));

    const char *path = NULL;
    TEST_CHECK_OK(ctx, fps_equipment_get_slot_mesh_path(&equip, FPS_EQUIP_JACKET, &path));
    TEST_CHECK_NOT_NULL(ctx, path);

    TEST_CHECK_OK(ctx, fps_equipment_get_slot_mesh_path(&equip, FPS_EQUIP_BACKPACK, &path));
    TEST_CHECK_NOT_NULL(ctx, path);
}

static void test_fps_equipment_invalid_case(TestCaseContext *ctx)
{
    uint32_t def = 0U;
    bool is_eq = false;
    TEST_CHECK_RESULT(ctx, fps_equipment_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_equipment_toggle_slot(NULL, 0U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_equipment_toggle_slot(&((FpsEquipment){0}), FPS_EQUIP_SLOT_COUNT, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_equipment_get_total_defense(NULL, &def), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_equipment_is_slot_equipped(NULL, 0U, &is_eq), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static const TestCaseDesc k_fps_equipment_cases[] = {
    {TEST_CASE_FPS_EQUIPMENT_INIT, test_fps_equipment_init_case},
    {TEST_CASE_FPS_EQUIPMENT_TOGGLE, test_fps_equipment_toggle_case},
    {TEST_CASE_FPS_EQUIPMENT_MESHES, test_fps_equipment_meshes_case},
    {TEST_CASE_FPS_EQUIPMENT_INVALID, test_fps_equipment_invalid_case}
};

static const TestSuiteDesc k_fps_equipment_suite = {
    TEST_FPS_EQUIPMENT_SUITE_NAME,
    k_fps_equipment_cases,
    sizeof(k_fps_equipment_cases) / sizeof(k_fps_equipment_cases[0])
};

void test_fps_equipment_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_equipment_suite);
}
