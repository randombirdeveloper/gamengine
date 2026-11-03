#include "game/test_fps_level_settings.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_level_settings.h"
#include "game/fps_level_settings_defs.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_level_settings_defs.h"
#include "memory/failing_allocator.h"

static void test_layout(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital));
    for (uint32_t door = FPS_U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += FPS_U32_ONE) {
        hospital.doors[door].is_open = true;
    }
    for (uint32_t door = FPS_U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += FPS_U32_ONE) {
        Vec3 start = hospital.doors[door].position;
        Vec3 corrected = {0};
        TEST_CHECK_OK(context, fps_hospital_check_wall_collision(&hospital, start, FPS_F32_HALF, &corrected));
        TEST_CHECK_FLOAT_NEAR(context, start.x, corrected.x, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, start.z, corrected.z, MATH_EPSILON_F32);
        hospital.doors[door].is_open = false;
        TEST_CHECK_OK(context, fps_hospital_check_wall_collision(&hospital, start, FPS_F32_HALF, &corrected));
        TEST_CHECK_TRUE(context, vec3_length_sq(vec3_sub(start, corrected)) > MATH_EPSILON_F32);
        hospital.doors[door].is_open = true;
    }
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->level_hospital = hospital;
    game->has_level_hospital = true;
    TEST_CHECK_OK(context, fps_game_restart(game));
    TEST_CHECK_FLOAT_NEAR(context, game->player.position.z, hospital.rooms[FPS_U32_ZERO].center.z, MATH_EPSILON_F32);
    uint32_t spawned = FPS_U32_ZERO;
    for (uint32_t room = FPS_U32_ONE; room < FPS_HOSPITAL_ROOM_COUNT; room += FPS_U32_ONE) {
        for (uint32_t index = FPS_U32_ZERO; index < hospital.rooms[room].monster_spawn_count; index += FPS_U32_ONE) {
            const FpsMonster *monster = &game->monsters[spawned++];
            uint32_t actual_room = FPS_U32_ZERO;
            TEST_CHECK_OK(context, fps_hospital_get_room_by_position(&hospital, monster->patrol_origin, &actual_room));
            TEST_CHECK_U32_EQ(context, actual_room, room);
            Vec3 corrected = {0};
            TEST_CHECK_OK(context, fps_hospital_check_wall_collision(&hospital, monster->position, FPS_F32_HALF, &corrected));
            TEST_CHECK_FLOAT_NEAR(context, vec3_length_sq(vec3_sub(corrected, monster->position)), FPS_F32_ZERO, MATH_EPSILON_F32);
        }
    }
    for (uint32_t index = FPS_U32_ZERO; index < game->monster_count; index += FPS_U32_ONE) {
        uint32_t room = FPS_U32_ZERO;
        TEST_CHECK_OK(context, fps_hospital_get_room_by_position(&hospital, game->monsters[index].patrol_origin, &room));
        if (room != FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE) { game->monsters[index].is_active = false; }
    }
    TEST_CHECK_OK(context, fps_game_update(game, &(FpsGameInput){.move_forward = FPS_F32_ZERO, .move_strafe = FPS_F32_ZERO, .look_yaw_degrees = FPS_F32_ZERO, .look_pitch_degrees = FPS_F32_ZERO, .sprint = false, .jump = false, .fire = false, .reload = false, .switch_slot = FPS_WEAPON_AK47}, MATH_EPSILON_F32, NULL));
    TEST_CHECK_FALSE(context, game->hospital.doors[FPS_HOSPITAL_DOOR_COUNT - FPS_U32_ONE].is_locked);
    TEST_CHECK_OK(context, fps_game_destroy(game));
    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_failures(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_RESULT(context, fps_level_settings_load(NULL, &fixture.vfs, &hospital), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_level_settings_load(context->allocator, NULL, &hospital), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_level_settings_load(context->allocator, &fixture.vfs, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    bool succeeded = false;
    for (size_t index = INDEX_STEP; index < TEST_FPS_LEVEL_OOM_LIMIT; index += INDEX_STEP) {
        FailingAllocator failing = {0};
        Allocator *allocator = NULL;
        TEST_CHECK_OK(context, failing_allocator_init(&failing, context->allocator, index, false, &allocator));
        EngineResult status = fps_level_settings_load(allocator, &fixture.vfs, &hospital);
        if (status == ENGINE_RESULT_OK) { succeeded = true; break; }
        TEST_CHECK_TRUE(context, status == ENGINE_RESULT_ERR_OUT_OF_MEMORY || status == ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    }
    TEST_CHECK_TRUE(context, succeeded);
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_LEVEL_SETTINGS_URI),
        (ByteSpan){(const uint8_t *)TEST_FPS_LEVEL_INVALID, sizeof(TEST_FPS_LEVEL_INVALID) - INDEX_STEP}));
    TEST_CHECK_RESULT(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_level_settings_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_FPS_LEVEL_VALID, test_layout}, {TEST_FPS_LEVEL_OOM, test_failures}};
    TestSuiteDesc suite = {TEST_FPS_LEVEL_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
