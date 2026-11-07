#include "game/test_fps_ceiling_light.h"
#include "game/test_fps_ceiling_light_defs.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_ceiling_light.h"
#include "game/fps_game.h"
#include "game/fps_shot_apply.h"
#include "game/fps_shot_defs.h"
#include "game/fps_weapon_settings_defs.h"
#include "math/scalar_ops.h"

static void test_state(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    for (uint32_t room = U32_ZERO; room < FPS_ROOM_LIGHT_COUNT; room += U32_ONE) {
        Vec3 position = game->room_lights.lamp_positions[room];
        TEST_CHECK_FLOAT_NEAR(context, position.y + game->room_lights.lamp_half_extents.y,
            game->hospital.rooms[room].extents.y, MATH_EPSILON_F32);
        TEST_CHECK_FLOAT_NEAR(context, position.x, game->hospital.rooms[room].center.x, MATH_EPSILON_F32);
    }
    TEST_CHECK_OK(context, fps_ceiling_light_break(&game->room_lights, U32_ZERO));
    TEST_CHECK_OK(context, fps_room_light_toggle(&game->room_lights, U32_ZERO, NULL));
    TEST_CHECK_OK(context, fps_room_light_set(&game->room_lights, U32_ZERO, true));
    TEST_CHECK_OK(context, fps_room_light_update(&game->room_lights, FPS_F32_ONE));
    TEST_CHECK_FALSE(context, fps_room_light_is_lit(&game->room_lights, U32_ZERO));
    TEST_CHECK_FLOAT_NEAR(context, fps_room_light_get_ambient(&game->room_lights, U32_ZERO), FPS_F32_ZERO, MATH_EPSILON_F32);
    TEST_CHECK_TRUE(context, fps_room_light_is_lit(&game->room_lights, U32_ONE));
    GameSaveData save = {0};
    TEST_CHECK_OK(context, fps_ceiling_light_save(&game->room_lights, &save));
    TEST_CHECK_U32_EQ(context, save.destroyed_obstacle_count, U32_ONE);
    FpsRoomLightManager restored = {0};
    TEST_CHECK_OK(context, fps_room_light_init(&restored, &game->hospital));
    TEST_CHECK_OK(context, fps_ceiling_light_load(&restored, &save));
    TEST_CHECK_TRUE(context, restored.is_broken[U32_ZERO]);
    TEST_CHECK_FALSE(context, restored.is_broken[U32_ONE]);
    save.destroyed_obstacle_count = GAME_SAVE_MAX_DESTROYED_OBJS;
    TEST_CHECK_RESULT(context, fps_ceiling_light_save(&game->room_lights, &save), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_RESULT(context, fps_ceiling_light_load(NULL, &save), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_shot(TestCaseContext *context)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ZERO;
    Vec3 lamp = game->room_lights.lamp_positions[U32_ZERO];
    game->player.position = game->hospital.rooms[U32_ZERO].center;
    game->player.position.z -= FPS_F32_ONE;
    Vec3 eye = game->player.position;
    eye.y += game->player.current_eye_height;
    Ray3 ray = ray3_create(eye, vec3_sub(lamp, eye));
    FpsSurfaceHit hit = {0};
    TEST_CHECK_OK(context, fps_ceiling_light_trace(&game->room_lights, ray, FPS_ROOM_EXTENTS_Y, &hit));
    TEST_CHECK_TRUE(context, hit.hit);
    TEST_CHECK_U32_EQ(context, hit.surface.kind, FPS_SURFACE_LIGHT);
    FpsSurfaceHit blocked = {.hit = true, .distance = FPS_F32_HALF};
    TEST_CHECK_OK(context, fps_ceiling_light_trace(&game->room_lights, ray, FPS_ROOM_EXTENTS_Y, &blocked));
    TEST_CHECK_FLOAT_NEAR(context, blocked.distance, FPS_F32_HALF, MATH_EPSILON_F32);
    uint32_t weapon = game->weapons.active_slot;
    game->weapons.settings.weapons[weapon].spread_base_degrees = FPS_F32_ZERO;
    game->weapons.settings.weapons[weapon].spread_step_degrees = FPS_F32_ZERO;
    float pitch = -atan2f(lamp.y - eye.y, lamp.z - eye.z);
    FpsShotRequest request = {.player = &game->player, .weapons = &game->weapons, .hospital = &game->hospital,
        .monsters = game->monsters, .monster_count = U32_ZERO, .shot_id = U64_ONE,
        .session_generation = game->session_generation, .camera_orientation = quat_from_euler(pitch, FPS_F32_ZERO, FPS_F32_ZERO),
        .room_lights = &game->room_lights};
    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS] = {0};
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT] = {0};
    FpsShotResult result = {.pellet_hits = pellets, .pellet_capacity = FPS_WEAPON_MAX_PELLETS,
        .monster_damages = damages, .damage_capacity = FPS_MONSTER_MAX_COUNT};
    TEST_CHECK_OK(context, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(context, result.accepted);
    TEST_CHECK_U32_EQ(context, pellets[U32_ZERO].surface_hit.surface.kind, FPS_SURFACE_LIGHT);
    TEST_CHECK_OK(context, fps_shot_apply_execute(game, &result, NULL));
    TEST_CHECK_TRUE(context, game->room_lights.is_broken[U32_ZERO]);
    hit.hit = false;
    TEST_CHECK_OK(context, fps_ceiling_light_trace(&game->room_lights, ray, FPS_ROOM_EXTENTS_Y, &hit));
    TEST_CHECK_FALSE(context, hit.hit);
    TEST_CHECK_OK(context, fps_game_destroy(game));
}

static void test_guards(TestCaseContext *context)
{
    FpsRoomLightManager manager = {0};
    FpsHospital hospital = {0};
    FpsRenderSettings settings = {0};
    FpsSurfaceHit hit = {0};
    TEST_CHECK_RESULT(context, fps_ceiling_light_configure(NULL, &hospital, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_configure(&manager, NULL, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_configure(&manager, &hospital, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_configure(&manager, &hospital, &settings), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_break(NULL, U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_break(&manager, FPS_ROOM_LIGHT_COUNT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_trace(NULL, (Ray3){0}, FPS_F32_ONE, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_trace(&manager, (Ray3){0}, NAN, &hit), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_ceiling_light_trace(&manager, (Ray3){0}, FPS_F32_ONE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_ceiling_light_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_CEILING_CASE_STATE, test_state}, {TEST_CEILING_CASE_SHOT, test_shot}, {TEST_CEILING_CASE_GUARDS, test_guards}};
    static const TestSuiteDesc suite = {TEST_CEILING_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
