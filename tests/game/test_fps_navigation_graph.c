#include "game/test_fps_navigation_graph.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_level_settings.h"
#include "game/fps_monster_world.h"
#include "game/fps_navigation_graph.h"
#include "game/test_fps_gpu_fixture.h"
#include "game/test_fps_gpu_fixture_defs.h"
#include "game/fps_level_settings_defs.h"
#include "game/test_fps_navigation_graph_defs.h"
static void test_route(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital));
    hospital.has_props = false;
    for (uint32_t door = U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += U32_ONE) {
        hospital.doors[door].is_locked = false;
        hospital.doors[door].is_open = door != TEST_NAV_GRAPH_CLOSED_DOOR;
    }
    FpsNavigationRequest request = {&hospital, hospital.rooms[TEST_NAV_GRAPH_START_ROOM].center, hospital.rooms[TEST_NAV_GRAPH_TARGET_ROOM].center};
    FpsMonsterNavPath path = {0};
    TEST_CHECK_OK(context, fps_navigation_graph_search(&request, &path));
    TEST_CHECK_TRUE(context, path.has_path);
    TEST_CHECK_TRUE(context, path.waypoint_count > U32_TWO);
    for (uint32_t door = U32_ZERO; door < FPS_HOSPITAL_DOOR_COUNT; door += U32_ONE) { hospital.doors[door].is_open = false; }
    TEST_CHECK_OK(context, fps_navigation_graph_search(&request, &path));
    TEST_CHECK_FALSE(context, path.has_path);
    TEST_CHECK_U32_EQ(context, path.waypoint_count, U32_ZERO);
    FpsMonster monster = {0};
    FpsPlayer player = {0};
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, request.start, FPS_F32_ZERO));
    TEST_CHECK_OK(context, fps_player_init(&player, request.target));
    monster.ai_state = FPS_AI_STATE_CHASE;
    uint32_t audio = U32_ZERO;
    uint32_t damage = U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_NAV_GRAPH_DELTA, &audio, &damage));
    TEST_CHECK_FALSE(context, monster.nav_path.has_path);
    TEST_CHECK_FLOAT_NEAR(context, vec3_distance(monster.position, request.start), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_U32_EQ(context, damage, U32_ZERO);
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_prop(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital));
    hospital.has_props = false;
    hospital.prop_instance_count = U32_ONE;
    FpsHospitalPropInstance *prop = &hospital.prop_instances[U32_ZERO];
    prop->entity_id = U32_ONE;
    prop->position = hospital.rooms[U32_ZERO].center;
    prop->scale = vec3_create(FPS_F32_ONE, FPS_F32_ONE, FPS_F32_ONE);
    prop->dimensions = vec3_create(TEST_NAV_GRAPH_PROP_SIZE, TEST_NAV_GRAPH_PROP_SIZE, TEST_NAV_GRAPH_PROP_SIZE);
    Vec3 start = prop->position;
    Vec3 target = prop->position;
    start.x -= TEST_NAV_GRAPH_LOCAL_OFFSET;
    target.x += TEST_NAV_GRAPH_LOCAL_OFFSET;
    FpsMonsterNavPath path = {0};
    TEST_CHECK_OK(context, fps_monster_nav_update_path(&path, &hospital, start, target, U32_ONE));
    TEST_CHECK_TRUE(context, path.has_path);
    TEST_CHECK_TRUE(context, path.waypoint_count > U32_ONE);
    prop->is_despawned = true;
    TEST_CHECK_OK(context, fps_monster_nav_update_path(&path, &hospital, start, target, U32_TWO));
    TEST_CHECK_TRUE(context, path.has_path);
    TEST_CHECK_U32_EQ(context, path.waypoint_count, U32_ONE);
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_settings(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    static const char missing[] = TEST_GPU_LEVEL_BASE;
    static const char invalid[] = TEST_GPU_LEVEL_BASE TEST_NAV_GRAPH_INVALID_SETTINGS;
    FpsHospital hospital = {0};
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_LEVEL_SETTINGS_URI),
        byte_span_from_parts((const uint8_t *)missing, sizeof(missing) - SIZE_ONE)));
    TEST_CHECK_RESULT(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    TEST_CHECK_OK(context, vfs_context_write_atomic(&fixture.vfs, string_view_from_cstr(FPS_LEVEL_SETTINGS_URI),
        byte_span_from_parts((const uint8_t *)invalid, sizeof(invalid) - SIZE_ONE)));
    TEST_CHECK_RESULT(context, fps_level_settings_load(context->allocator, &fixture.vfs, &hospital), ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION);
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_guards(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsMonsterNavPath path = {0};
    FpsNavigationRequest request = {0};
    request.hospital = &hospital;
    TEST_CHECK_RESULT(context, fps_navigation_graph_search(NULL, &path), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_navigation_graph_search(&request, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    request.start.x = NAN;
    TEST_CHECK_RESULT(context, fps_navigation_graph_search(&request, &path), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}
void test_fps_navigation_graph_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_NAV_GRAPH_ROUTE, test_route}, {TEST_NAV_GRAPH_PROP, test_prop},
        {TEST_NAV_GRAPH_GUARDS, test_guards}, {TEST_NAV_GRAPH_SETTINGS, test_settings}};
    TestSuiteDesc suite = {TEST_NAV_GRAPH_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
