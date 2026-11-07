#include "game/test_fps_room_light.h"
#include <string.h>
#include <math.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_interaction_focus.h"
#include "game/fps_interaction_focus_defs.h"
#include "game/fps_player.h"
#include "game/fps_room_light.h"
#include "game/fps_surface_query.h"
#include "game/test_fps_room_light_defs.h"

static void test_light_init(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_room_light_init(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsRoomLightManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&mgr, &hospital));
    TEST_CHECK_U32_EQ(ctx, mgr.room_count, FPS_ROOM_LIGHT_COUNT);

    for (uint32_t i = INDEX_FIRST; i < FPS_ROOM_LIGHT_COUNT; ++i) {
        TEST_CHECK_TRUE(ctx, fps_room_light_is_lit(&mgr, i));
        TEST_CHECK_FLOAT_NEAR(ctx, fps_room_light_get_ambient(&mgr, i), FPS_ROOM_LIGHT_DEFAULT_AMBIENT, 0.001f);
    }
}

static void test_light_toggle(TestCaseContext *ctx)
{
    FpsRoomLightManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&mgr, NULL));

    bool new_state = true;
    TEST_CHECK_OK(ctx, fps_room_light_toggle(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0, &new_state));
    TEST_CHECK_FALSE(ctx, new_state);
    TEST_CHECK_FALSE(ctx, fps_room_light_is_lit(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0));
    TEST_CHECK_TRUE(ctx, fps_room_light_is_lit(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_1));

    TEST_CHECK_OK(ctx, fps_room_light_toggle(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0, &new_state));
    TEST_CHECK_TRUE(ctx, new_state);
    TEST_CHECK_TRUE(ctx, fps_room_light_is_lit(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0));

    TEST_CHECK_RESULT(ctx, fps_room_light_toggle(&mgr, 999U, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_room_light_set(&mgr, 999U, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_light_switch(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsRoomLightManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&mgr, &hospital));

    Vec3 near_switch = mgr.switch_positions[TEST_FPS_ROOM_LIGHT_ROOM_0];
    near_switch.x += 0.2f;

    uint32_t found_room = 99U;
    bool found = false;
    TEST_CHECK_OK(ctx, fps_room_light_find_switch(&mgr, near_switch, 1.0f, &found_room, &found));
    TEST_CHECK_TRUE(ctx, found);
    TEST_CHECK_U32_EQ(ctx, found_room, TEST_FPS_ROOM_LIGHT_ROOM_0);

    Vec3 far_away = vec3_create(500.0f, 0.0f, 500.0f);
    TEST_CHECK_OK(ctx, fps_room_light_find_switch(&mgr, far_away, 1.0f, &found_room, &found));
    TEST_CHECK_FALSE(ctx, found);
}

static void test_light_update(TestCaseContext *ctx)
{
    FpsRoomLightManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&mgr, NULL));

    TEST_CHECK_OK(ctx, fps_room_light_set(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0, false));
    TEST_CHECK_OK(ctx, fps_room_light_update(&mgr, TEST_FPS_ROOM_LIGHT_DELTA_T));

    float amb = fps_room_light_get_ambient(&mgr, TEST_FPS_ROOM_LIGHT_ROOM_0);
    TEST_CHECK_TRUE(ctx, amb < FPS_ROOM_LIGHT_DEFAULT_AMBIENT);

    TEST_CHECK_RESULT(ctx, fps_room_light_update(NULL, 0.1f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_room_light_update(&mgr, -1.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_light_focus(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    FpsRoomLightManager mgr = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&mgr, &hospital));

    FpsInteractionFocusConfig config = {0};
    TEST_CHECK_OK(ctx, fps_interaction_focus_default_config(&config));
    config.reach_distance = 3.0f;

    FpsPlayer player = {0};
    Vec3 sw_pos = mgr.switch_positions[TEST_FPS_ROOM_LIGHT_ROOM_0];
    player.position = vec3_create(sw_pos.x, sw_pos.y - 1.6f, sw_pos.z - 1.5f);
    player.current_eye_height = 1.6f;
    player.yaw_degrees = 0.0f;
    player.pitch_degrees = 0.0f;

    FpsInteractionFocus focus = {0};
    TEST_CHECK_RESULT(ctx, fps_room_light_evaluate_focus(NULL, &config, &player, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_room_light_evaluate_focus(&mgr, NULL, &player, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_room_light_evaluate_focus(&mgr, &config, NULL, &focus), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_room_light_evaluate_focus(&mgr, &config, &player, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, fps_room_light_evaluate_focus(&mgr, &config, &player, &focus));
    TEST_CHECK_TRUE(ctx, focus.has_focus);
    TEST_CHECK_U32_EQ(ctx, focus.target_kind, (uint32_t)FPS_FOCUS_TARGET_LIGHT_SWITCH);
    TEST_CHECK_U32_EQ(ctx, focus.action_kind, (uint32_t)FPS_INTERACT_ACTION_LIGHT_TOGGLE);
    TEST_CHECK_U32_EQ(ctx, focus.target_index, TEST_FPS_ROOM_LIGHT_ROOM_0);

    player.yaw_degrees = 180.0f;
    FpsInteractionFocus away_focus = {0};
    TEST_CHECK_OK(ctx, fps_room_light_evaluate_focus(&mgr, &config, &player, &away_focus));
    TEST_CHECK_FALSE(ctx, away_focus.has_focus);
}

static void test_switch_wall_mount(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    FpsRoomLightManager manager = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    TEST_CHECK_OK(ctx, fps_room_light_init(&manager, &hospital));
    for (uint32_t room_index = INDEX_FIRST; room_index < manager.room_count; room_index += U32_ONE) {
        Vec3 position = manager.switch_positions[room_index];
        Vec3 extents = manager.switch_half_extents[room_index];
        AABB3 button = aabb3_create(vec3_sub(position, extents), vec3_add(position, extents));
        FpsSurfaceList surfaces = {0};
        TEST_CHECK_OK(ctx, fps_surface_query_room(&hospital, room_index, &surfaces));
        bool mounted = false;
        for (size_t surface_index = INDEX_FIRST; surface_index < surfaces.count; surface_index += INDEX_STEP) {
            const FpsWorldSurface *surface = &surfaces.entries[surface_index];
            if (surface->kind != FPS_SURFACE_WALL) { continue; }
            AABB3 wall = surface->bounds;
            bool along_x = aabb3_extents(wall).x > aabb3_extents(wall).z;
            bool contact = along_x ?
                (fabsf(button.max.z - wall.min.z) <= FPS_ROOM_LIGHT_EPSILON ||
                 fabsf(button.min.z - wall.max.z) <= FPS_ROOM_LIGHT_EPSILON) :
                (fabsf(button.max.x - wall.min.x) <= FPS_ROOM_LIGHT_EPSILON ||
                 fabsf(button.min.x - wall.max.x) <= FPS_ROOM_LIGHT_EPSILON);
            bool fits = along_x ?
                button.min.x >= wall.min.x - FPS_ROOM_LIGHT_EPSILON && button.max.x <= wall.max.x + FPS_ROOM_LIGHT_EPSILON :
                button.min.z >= wall.min.z - FPS_ROOM_LIGHT_EPSILON && button.max.z <= wall.max.z + FPS_ROOM_LIGHT_EPSILON;
            if (contact && fits && button.min.y >= wall.min.y && button.max.y <= wall.max.y) { mounted = true; }
        }
        TEST_CHECK_TRUE(ctx, mounted);
        hospital.doors[room_index].is_open = true;
    }
    FpsRoomLightManager opened = {0};
    TEST_CHECK_OK(ctx, fps_room_light_init(&opened, &hospital));
    for (uint32_t room_index = INDEX_FIRST; room_index < manager.room_count; room_index += U32_ONE) {
        TEST_CHECK_FLOAT_NEAR(ctx, vec3_distance_sq(manager.switch_positions[room_index], opened.switch_positions[room_index]),
            FPS_ROOM_LIGHT_F32_ZERO, FPS_ROOM_LIGHT_EPSILON);
    }
}

static void test_switch_invalid_geometry(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    FpsRoomLightManager manager = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    hospital.rooms[TEST_FPS_ROOM_LIGHT_ROOM_0].extents.x = FPS_ROOM_LIGHT_F32_ZERO;
    TEST_CHECK_RESULT(ctx, fps_room_light_init(&manager, &hospital), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));
    hospital.rooms[TEST_FPS_ROOM_LIGHT_ROOM_0].extents.y = FPS_ROOM_LIGHT_SWITCH_HALF_HEIGHT;
    TEST_CHECK_RESULT(ctx, fps_room_light_init(&manager, &hospital), ENGINE_RESULT_ERR_NOT_FOUND);
}

void test_fps_room_light_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        { TEST_FPS_ROOM_LIGHT_CASE_INIT, test_light_init },
        { TEST_FPS_ROOM_LIGHT_CASE_TOGGLE, test_light_toggle },
        { TEST_FPS_ROOM_LIGHT_CASE_SWITCH, test_light_switch },
        { TEST_FPS_ROOM_LIGHT_CASE_UPDATE, test_light_update },
        { TEST_FPS_ROOM_LIGHT_CASE_FOCUS, test_light_focus },
        { TEST_FPS_ROOM_LIGHT_CASE_MOUNT, test_switch_wall_mount },
        { TEST_FPS_ROOM_LIGHT_CASE_GEOMETRY, test_switch_invalid_geometry }
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_ROOM_LIGHT_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
