#include "game/test_fps_monster_world.h"
#include <math.h>
#include "framework/test_assertions.h"
#include "game/fps_monster_world.h"
#include "game/test_fps_monster_world_defs.h"

static void test_occluded_attack(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsMonster monster = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    Vec3 player_position = hospital.doors[FPS_U32_ZERO].position;
    player_position.z -= TEST_MONSTER_WORLD_DOOR_OFFSET;
    Vec3 monster_position = hospital.doors[FPS_U32_ZERO].position;
    monster_position.z += TEST_MONSTER_WORLD_DOOR_OFFSET;
    TEST_CHECK_OK(context, fps_player_init(&player, player_position));
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, monster_position, FPS_F32_ZERO));
    monster.ai_state = FPS_AI_STATE_ATTACK;
    monster.anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    monster.anim_ctrl.anim_time = monster.anim_ctrl.attack_marker_time;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_U32_EQ(context, damage, FPS_U32_ZERO);
    hospital.doors[FPS_U32_ZERO].is_open = true;
    monster.ai_state = FPS_AI_STATE_ATTACK;
    monster.anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    monster.anim_ctrl.anim_time = monster.anim_ctrl.attack_marker_time;
    monster.anim_ctrl.attack_dealt_damage = false;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_TRUE(context, damage > FPS_U32_ZERO);
    TEST_CHECK_RESULT(context, fps_monster_step_world(NULL, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_step_world(&monster, NULL, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_step_world(&monster, &hospital, NULL, TEST_MONSTER_WORLD_DELTA, &audio, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_monster_step_world(&monster, &hospital, &player, NAN, &audio, &damage), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_blindness(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsMonster monster = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    Vec3 player_position = hospital.doors[FPS_U32_ZERO].position;
    Vec3 monster_position = hospital.doors[FPS_U32_ZERO].position;
    TEST_CHECK_OK(context, fps_player_init(&player, player_position));
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, monster_position, FPS_F32_ZERO));
    hospital.doors[FPS_U32_ZERO].is_open = true;
    monster.ai_state = FPS_AI_STATE_ATTACK;
    monster.anim_ctrl.anim_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    monster.anim_ctrl.anim_time = monster.anim_ctrl.attack_marker_time;
    monster.blindness.is_blind = true;
    monster.blindness.remaining_seconds = TEST_MONSTER_BLIND_DURATION;
    monster.blindness.total_seconds = TEST_MONSTER_BLIND_DURATION;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_U32_EQ(context, damage, FPS_U32_ZERO);
    TEST_CHECK_TRUE(context, monster.blindness.is_blind);
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_BLIND_DURATION + TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_FALSE(context, monster.blindness.is_blind);
}

static void test_distant_los_culling(TestCaseContext *context)
{
    FpsHospital hospital = {0};
    FpsPlayer player = {0};
    FpsMonster monster = {0};
    TEST_CHECK_OK(context, fps_hospital_init(&hospital));
    TEST_CHECK_OK(context, fps_player_init(&player, hospital.rooms[FPS_U32_ZERO].center));
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, hospital.rooms[FPS_HOSPITAL_ROOM_COUNT - FPS_U32_ONE].center, FPS_F32_ZERO));
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t damage = FPS_U32_ZERO;
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_U32_EQ(context, monster.ai_state, FPS_AI_STATE_IDLE);
    TEST_CHECK_FALSE(context, monster.perception.has_line_of_sight);
    Vec3 near_pos = player.position;
    near_pos.z -= TEST_MONSTER_WORLD_NEAR_DIST;
    TEST_CHECK_OK(context, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, near_pos, FPS_F32_ZERO));
    TEST_CHECK_OK(context, fps_monster_step_world(&monster, &hospital, &player, TEST_MONSTER_WORLD_DELTA, &audio, &damage));
    TEST_CHECK_U32_EQ(context, monster.ai_state, FPS_AI_STATE_CHASE);
}

void test_fps_monster_world_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MONSTER_WORLD_CASE, test_occluded_attack},
        {TEST_MONSTER_WORLD_CASE_BLIND, test_blindness},
        {TEST_MONSTER_WORLD_CASE_DISTANT, test_distant_los_culling}
    };
    TestSuiteDesc suite = {TEST_MONSTER_WORLD_SUITE, cases, sizeof(cases) / sizeof(cases[FPS_U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
