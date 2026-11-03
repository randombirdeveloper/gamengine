#include "game/test_fps_melee.h"
#include <string.h>
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/fps_hospital.h"
#include "game/fps_melee.h"
#include "game/test_fps_melee_defs.h"
#include "math/math_defs.h"

static void test_melee_miss(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_KNIFE_SLASH);
    TEST_CHECK_U32_EQ(ctx, melee.phase, FPS_MELEE_PHASE_WINDUP);

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));

    Vec3 root = vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_ZERO_F32);
    Vec3 tip = vec3_create(MATH_ZERO_F32, MATH_ONE_F32, MATH_HALF_F32);

    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT, NULL, root, tip, &player,
        NULL, SIZE_ZERO, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));
    TEST_CHECK_SIZE_EQ(ctx, hit_count, SIZE_ZERO);
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_NONE);
}

static void test_melee_contact(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));

    FpsMonster monster = {0};
    Vec3 m_pos = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, m_pos, MATH_ZERO_F32));
    monster.yaw_degrees = TEST_MELEE_YAW_FRONT;

    Vec3 root = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_ZERO_F32);
    Vec3 tip = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_HALF_F32);
    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, melee.windup_duration, NULL, root, tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    Vec3 swing_tip = vec3_create(MATH_HALF_F32, FPS_HEIGHT_CROUCH, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT_STEP, NULL, root, swing_tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    TEST_CHECK_SIZE_EQ(ctx, hit_count, SIZE_ONE);
    TEST_CHECK_U32_EQ(ctx, hits[INDEX_FIRST].damage, TEST_MELEE_SLASH_DMG);
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_KNIFE_HIT);
}

static void test_melee_wall_blocks(TestCaseContext *ctx)
{
    FpsHospital hospital = {0};
    TEST_CHECK_OK(ctx, fps_hospital_init(&hospital));

    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));

    Vec3 door_pos = hospital.doors[INDEX_FIRST].position;
    Vec3 player_pos = door_pos;
    player_pos.z -= MATH_ONE_F32;
    Vec3 monster_pos = door_pos;
    monster_pos.z += MATH_ONE_F32;

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, player_pos));

    FpsMonster monster = {0};
    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, monster_pos, MATH_ZERO_F32));

    Vec3 root = player_pos;
    root.y += FPS_HEIGHT_CROUCH;
    Vec3 tip = root;
    tip.z += MATH_HALF_F32;

    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, melee.windup_duration, &hospital, root, tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    Vec3 swing_tip = tip;
    swing_tip.x += MATH_HALF_F32;
    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT_STEP, &hospital, root, swing_tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    TEST_CHECK_SIZE_EQ(ctx, hit_count, SIZE_ZERO);
}

static void test_melee_multi_target_single_hit(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));

    FpsMonster monsters[U32_TWO] = {0};
    Vec3 m0_pos = vec3_create(-MATH_HALF_F32, MATH_ZERO_F32, MATH_ONE_F32);
    Vec3 m1_pos = vec3_create(MATH_HALF_F32, MATH_ZERO_F32, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_monster_init(&monsters[INDEX_FIRST], FPS_MONSTER_ZOMBIE, m0_pos, MATH_ZERO_F32));
    TEST_CHECK_OK(ctx, fps_monster_init(&monsters[INDEX_STEP], FPS_MONSTER_ZOMBIE, m1_pos, MATH_ZERO_F32));

    Vec3 root = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_ZERO_F32);
    Vec3 tip = vec3_create(-MATH_HALF_F32, FPS_HEIGHT_CROUCH, MATH_ONE_F32);

    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, melee.windup_duration, NULL, root, tip, &player,
        monsters, (size_t)U32_TWO, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    Vec3 swing_mid = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT_STEP, NULL, root, swing_mid, &player,
        monsters, (size_t)U32_TWO, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));
    TEST_CHECK_TRUE(ctx, hit_count >= SIZE_ONE);

    Vec3 swing_end = vec3_create(MATH_HALF_F32, FPS_HEIGHT_CROUCH, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT_STEP, NULL, root, swing_end, &player,
        monsters, (size_t)U32_TWO, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    TEST_CHECK_TRUE(ctx, melee.hit_count <= U32_TWO);
}

static void test_melee_backstab(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));

    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));

    FpsMonster monster = {0};
    Vec3 m_pos = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, m_pos, MATH_ZERO_F32));
    monster.yaw_degrees = TEST_MELEE_YAW_FRONT;
    monster.yaw_degrees = MATH_ZERO_F32;

    Vec3 root = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_ZERO_F32);
    Vec3 tip = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_HALF_F32);
    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, melee.windup_duration, NULL, root, tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    Vec3 swing_tip = vec3_create(MATH_ZERO_F32, FPS_HEIGHT_CROUCH, MATH_ONE_F32);
    TEST_CHECK_OK(ctx, fps_melee_step(&melee, TEST_MELEE_DT_STEP, NULL, root, swing_tip, &player,
        &monster, SIZE_ONE, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));

    TEST_CHECK_SIZE_EQ(ctx, hit_count, SIZE_ONE);
    TEST_CHECK_TRUE(ctx, hits[INDEX_FIRST].is_backstab);
    TEST_CHECK_U32_EQ(ctx, hits[INDEX_FIRST].damage, TEST_MELEE_BACKSTAB_DMG);
}

static void test_melee_cancel_phases(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    TEST_CHECK_OK(ctx, fps_melee_init(&melee));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));
    TEST_CHECK_U32_EQ(ctx, melee.phase, FPS_MELEE_PHASE_WINDUP);

    TEST_CHECK_OK(ctx, fps_melee_cancel(&melee));
    TEST_CHECK_U32_EQ(ctx, melee.phase, FPS_MELEE_PHASE_IDLE);
    TEST_CHECK_FALSE(ctx, melee.has_prev_pose);

    TEST_CHECK_OK(ctx, fps_melee_start_attack(&melee, &audio));
    FpsPlayer player = {0};
    TEST_CHECK_OK(ctx, fps_player_init(&player, vec3_zero()));
    Vec3 root = vec3_zero();
    Vec3 tip = vec3_zero();
    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_OK(ctx, fps_melee_step(&melee, melee.windup_duration + TEST_MELEE_DT_STEP, NULL,
        root, tip, &player, NULL, SIZE_ZERO, TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count));
    TEST_CHECK_U32_EQ(ctx, melee.phase, FPS_MELEE_PHASE_ACTIVE);

    TEST_CHECK_OK(ctx, fps_melee_cancel(&melee));
    TEST_CHECK_U32_EQ(ctx, melee.phase, FPS_MELEE_PHASE_IDLE);
}

static void test_invalid_argument_guards(TestCaseContext *ctx)
{
    FpsMeleeState melee = {0};
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    FpsPlayer player = {0};
    Vec3 pos = vec3_zero();
    FpsMeleeHit hits[FPS_MELEE_MAX_TARGETS] = {0};
    size_t hit_count = SIZE_ZERO;

    TEST_CHECK_RESULT(ctx, fps_melee_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_start_attack(NULL, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_start_attack(&melee, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_cancel(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_step(NULL, TEST_MELEE_DT, NULL, pos, pos, &player, NULL, SIZE_ZERO,
        TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_step(&melee, TEST_MELEE_DT, NULL, pos, pos, NULL, NULL, SIZE_ZERO,
        TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_step(&melee, TEST_MELEE_DT, NULL, pos, pos, &player, NULL, SIZE_ZERO,
        TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, NULL, hits, &hit_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_melee_step(&melee, TEST_MELEE_DT_INVALID, NULL, pos, pos, &player, NULL, SIZE_ZERO,
        TEST_MELEE_BACKSTAB_DMG, TEST_MELEE_SLASH_DMG, &audio, hits, &hit_count), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_melee_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_MELEE_CASE_MISS, test_melee_miss},
        {TEST_MELEE_CASE_CONTACT, test_melee_contact},
        {TEST_MELEE_CASE_WALL, test_melee_wall_blocks},
        {TEST_MELEE_CASE_MULTI, test_melee_multi_target_single_hit},
        {TEST_MELEE_CASE_BACKSTAB, test_melee_backstab},
        {TEST_MELEE_CASE_CANCEL, test_melee_cancel_phases},
        {TEST_MELEE_CASE_GUARDS, test_invalid_argument_guards}
    };
    TestSuiteDesc suite = {TEST_MELEE_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
