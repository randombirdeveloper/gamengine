#include "game/test_fps_scare_director.h"
#include <math.h>
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_game.h"
#include "game/fps_hospital.h"
#include "game/fps_hospital_geometry.h"
#include "game/fps_monster_defs.h"
#include "game/fps_player.h"
#include "game/fps_player_defs.h"
#include "game/fps_scare_director.h"
#include "game/test_fps_scare_director_defs.h"

static void test_scare_init(TestCaseContext *ctx)
{
    TEST_CHECK_RESULT(ctx, fps_scare_director_init(NULL, 0U, false), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    FpsScareDirector dir = {0};
    TEST_CHECK_OK(ctx, fps_scare_director_init(&dir, TEST_FPS_SCARE_SEED, false));
    TEST_CHECK_U32_EQ(ctx, dir.state, FPS_SCARE_STATE_IDLE);
    TEST_CHECK_FALSE(ctx, dir.reduced_scares);
    TEST_CHECK_U32_EQ(ctx, dir.scare_count, U32_ZERO);

    TEST_CHECK_OK(ctx, fps_scare_director_set_reduced(&dir, true));
    TEST_CHECK_TRUE(ctx, dir.reduced_scares);
}

static void test_scare_behind_pos(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_ROOM_0_Z)));

    player.yaw_degrees = FPS_F32_ZERO;
    Vec3 pos = {0};
    float yaw = FPS_F32_ZERO;

    TEST_CHECK_OK(ctx, fps_scare_director_compute_behind_position(
        &player, &hospital, FPS_SCARE_BEHIND_DISTANCE, &pos, &yaw));
    TEST_CHECK_FLOAT_NEAR(ctx, yaw, FPS_F32_ZERO, TEST_FPS_SCARE_EPSILON);
    TEST_CHECK_TRUE(ctx, pos.z < player.position.z);

    player.yaw_degrees = 90.0f;
    TEST_CHECK_OK(ctx, fps_scare_director_compute_behind_position(
        &player, &hospital, FPS_SCARE_BEHIND_DISTANCE, &pos, &yaw));
    TEST_CHECK_FLOAT_NEAR(ctx, yaw, 90.0f, TEST_FPS_SCARE_EPSILON);
    TEST_CHECK_TRUE(ctx, pos.x < player.position.x);

    player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_SCARE_NEAR_WALL_Z);
    player.yaw_degrees = FPS_F32_ZERO;
    TEST_CHECK_OK(ctx, fps_scare_director_compute_behind_position(
        &player, &hospital, FPS_SCARE_BEHIND_DISTANCE, &pos, &yaw));
    TEST_CHECK_TRUE(ctx, pos.z > TEST_FPS_SCARE_SOUTH_WALL_Z);
    float wall_dist = vec3_distance(pos, player.position);
    TEST_CHECK_TRUE(ctx, wall_dist >= FPS_SCARE_MIN_CLEARANCE);
    Ray3 wall_ray = ray3_create(vec3_create(pos.x, FPS_F32_ONE, pos.z),
        vec3_normalize(vec3_sub(player.position, pos)));
    float hit_d = FPS_F32_ZERO;
    bool hit = false;
    TEST_CHECK_OK(ctx, fps_hospital_raycast(&hospital, wall_ray, wall_dist, &hit_d, &hit));
    TEST_CHECK_FALSE(ctx, hit);

    player.position = vec3_create(TEST_FPS_SCARE_CORNER_X, FPS_F32_ZERO, TEST_FPS_SCARE_CORNER_Z);
    player.yaw_degrees = TEST_FPS_SCARE_CORNER_YAW;
    TEST_CHECK_OK(ctx, fps_scare_director_compute_behind_position(
        &player, &hospital, FPS_SCARE_BEHIND_DISTANCE, &pos, &yaw));
    TEST_CHECK_TRUE(ctx, pos.x > TEST_FPS_SCARE_WEST_WALL_X && pos.z > TEST_FPS_SCARE_SOUTH_WALL_Z);
    TEST_CHECK_TRUE(ctx, vec3_distance(pos, player.position) >= FPS_SCARE_MIN_CLEARANCE);

    TEST_CHECK_RESULT(ctx, fps_scare_director_compute_behind_position(
        NULL, &hospital, 3.0f, &pos, &yaw), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_scare_eligible(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsScareDirector dir = {0};
    TEST_CHECK_OK(ctx, fps_scare_director_init(&dir, TEST_FPS_SCARE_SEED, false));

    FpsGame game = {0};
    game.hospital = hospital;
    TEST_CHECK_OK(ctx, fps_player_init(&game.player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_ROOM_0_Z)));

    game.player.is_moving = false;
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));

    game.player.is_moving = true;
    TEST_CHECK_TRUE(ctx, fps_scare_director_is_eligible(&dir, &game));

    dir.reduced_scares = true;
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));
    dir.reduced_scares = false;

    game.is_paused = true;
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));
    game.is_paused = false;

    game.player.health = 20U;
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));
    game.player.health = 100U;

    game.monster_count = U32_ONE;
    game.monsters[INDEX_FIRST].is_active = true;
    game.monsters[INDEX_FIRST].position = vec3_create(2.0f, FPS_F32_ZERO, FPS_ROOM_0_Z);
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));

    game.monsters[INDEX_FIRST].position = vec3_create(20.0f, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, fps_scare_director_is_eligible(&dir, &game));
}

static void test_scare_trigger(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsScareDirector dir = {0};
    TEST_CHECK_OK(ctx, fps_scare_director_init(&dir, TEST_FPS_SCARE_SEED, false));

    FpsGame game = {0};
    game.hospital = hospital;
    TEST_CHECK_OK(ctx, fps_player_init(&game.player, vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_ROOM_0_Z)));
    game.player.is_moving = true;

    FpsScareEvent event = {0};
    TEST_CHECK_OK(ctx, fps_scare_director_trigger_manual(
        &dir, &game, FPS_SCARE_KIND_BEHIND_LUNGE, &event));

    TEST_CHECK_TRUE(ctx, event.is_triggered);
    TEST_CHECK_U32_EQ(ctx, game.monster_count, U32_ONE);
    TEST_CHECK_U32_EQ(ctx, game.monsters[INDEX_FIRST].monster_kind, FPS_MONSTER_CRAWLER);
    TEST_CHECK_U32_EQ(ctx, game.monsters[INDEX_FIRST].ai_state, FPS_AI_STATE_CHASE);
    TEST_CHECK_U32_EQ(ctx, game.monsters[INDEX_FIRST].damage, FPS_SCARE_CAPPED_DAMAGE);

    TEST_CHECK_U32_EQ(ctx, dir.state, FPS_SCARE_STATE_COOLDOWN);
    TEST_CHECK_FLOAT_NEAR(ctx, dir.cooldown_timer, FPS_SCARE_DEFAULT_COOLDOWN, TEST_FPS_SCARE_EPSILON);
    TEST_CHECK_U32_EQ(ctx, dir.scare_count, U32_ONE);
    TEST_CHECK_TRUE(ctx, dir.flinch_timer > FPS_F32_ZERO);

    TEST_CHECK_OK(ctx, fps_scare_director_step(&dir, &game, FPS_SCARE_DEFAULT_COOLDOWN + 1.0f, NULL));
    TEST_CHECK_U32_EQ(ctx, dir.state, FPS_SCARE_STATE_IDLE);
    TEST_CHECK_FLOAT_NEAR(ctx, dir.cooldown_timer, FPS_F32_ZERO, TEST_FPS_SCARE_EPSILON);

    TEST_CHECK_OK(ctx, fps_room_light_init(&game.room_lights, &game.hospital));
    game.player.position = vec3_create(TEST_FPS_SCARE_ROOM1_X, FPS_F32_ZERO, TEST_FPS_SCARE_ROOM1_Z);
    game.hospital.active_room_index = U32_ZERO;
    TEST_CHECK_TRUE(ctx, game.room_lights.is_lit[U32_ONE]);
    TEST_CHECK_OK(ctx, fps_scare_director_trigger_manual(
        &dir, &game, FPS_SCARE_KIND_LIGHT_CUT, &event));
    TEST_CHECK_U32_EQ(ctx, game.hospital.active_room_index, U32_ONE);
    TEST_CHECK_FALSE(ctx, game.room_lights.is_lit[U32_ONE]);
    TEST_CHECK_U32_EQ(ctx, game.monsters[U32_ONE].monster_kind, FPS_MONSTER_MUTANT);

    game.hospital.doors[INDEX_FIRST].is_open = true;
    game.hospital.doors[U32_ONE].is_open = true;
    game.player.pitch_degrees = FPS_PLAYER_PITCH_MAX;
    TEST_CHECK_OK(ctx, fps_scare_director_trigger_manual(
        &dir, &game, FPS_SCARE_KIND_DOOR_SLAM, &event));
    TEST_CHECK_TRUE(ctx, game.hospital.doors[INDEX_FIRST].is_open);
    TEST_CHECK_FALSE(ctx, game.hospital.doors[U32_ONE].is_open);
    TEST_CHECK_U32_EQ(ctx, game.monsters[FPS_U32_TWO].monster_kind, FPS_MONSTER_ZOMBIE);
    TEST_CHECK_FLOAT_NEAR(ctx, game.player.pitch_degrees, FPS_PLAYER_PITCH_MAX, TEST_FPS_SCARE_EPSILON);

    game.monster_count = FPS_MONSTER_MAX_COUNT;
    for (uint32_t i = U32_ZERO; i < FPS_MONSTER_MAX_COUNT; i += U32_ONE) {
        game.monsters[i].is_active = false;
        game.monsters[i].max_health = U32_ONE;
        game.monsters[i].anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
        game.monsters[i].anim_ctrl.death_duration = FPS_F32_ONE;
        game.monsters[i].anim_ctrl.anim_time = FPS_F32_HALF;
    }
    TEST_CHECK_FALSE(ctx, fps_scare_director_is_eligible(&dir, &game));
    TEST_CHECK_RESULT(ctx, fps_scare_director_trigger_manual(
        &dir, &game, FPS_SCARE_KIND_BEHIND_LUNGE, &event), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    game.monsters[INDEX_FIRST].anim_ctrl.anim_time = FPS_F32_ONE;
    TEST_CHECK_TRUE(ctx, fps_scare_director_is_eligible(&dir, &game));
    TEST_CHECK_OK(ctx, fps_scare_director_trigger_manual(
        &dir, &game, FPS_SCARE_KIND_BEHIND_LUNGE, &event));
    TEST_CHECK_U32_EQ(ctx, game.monster_count, FPS_MONSTER_MAX_COUNT);
    TEST_CHECK_TRUE(ctx, game.monsters[INDEX_FIRST].is_active);
}

void test_fps_scare_director_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_SCARE_CASE_INIT, test_scare_init},
        {TEST_FPS_SCARE_CASE_BEHIND, test_scare_behind_pos},
        {TEST_FPS_SCARE_CASE_ELIGIBLE, test_scare_eligible},
        {TEST_FPS_SCARE_CASE_TRIGGER, test_scare_trigger}
    };
    static const TestSuiteDesc suite = {
        TEST_FPS_SCARE_DIRECTOR_SUITE,
        cases,
        sizeof(cases) / sizeof(cases[INDEX_FIRST])
    };
    test_runner_register_suite(runner, &suite);
}
