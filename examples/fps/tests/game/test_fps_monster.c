#include "game/test_fps_monster.h"
#include <math.h>
#include <stddef.h>
#include "framework/test_assertions.h"
#include "game/fps_monster.h"
#include "game/fps_monster_defs.h"
#include "game/test_fps_monster_defs.h"

static void test_fps_monster_init_case(TestCaseContext *ctx)
{
    FpsMonster zombie;
    TEST_CHECK_OK(ctx, fps_monster_init(&zombie, FPS_MONSTER_ZOMBIE, vec3_zero(), 0.0f));
    TEST_CHECK_U32_EQ(ctx, zombie.health, FPS_ZOMBIE_HP);
    TEST_CHECK_U32_EQ(ctx, zombie.ai_state, FPS_AI_STATE_IDLE);

    FpsMonster crawler;
    TEST_CHECK_OK(ctx, fps_monster_init(&crawler, FPS_MONSTER_CRAWLER, vec3_zero(), 5.0f));
    TEST_CHECK_U32_EQ(ctx, crawler.health, FPS_CRAWLER_HP);
    TEST_CHECK_U32_EQ(ctx, crawler.ai_state, FPS_AI_STATE_PATROL);

    FpsMonster tank;
    TEST_CHECK_OK(ctx, fps_monster_init(&tank, FPS_MONSTER_TANK, vec3_zero(), 0.0f));
    TEST_CHECK_U32_EQ(ctx, tank.health, FPS_TANK_HP);

    FpsMonster golem;
    TEST_CHECK_OK(ctx, fps_monster_init(&golem, FPS_MONSTER_GOLEM, vec3_zero(), 0.0f));
    TEST_CHECK_U32_EQ(ctx, golem.health, FPS_GOLEM_HP);

    FpsMonster mutant;
    TEST_CHECK_OK(ctx, fps_monster_init(&mutant, FPS_MONSTER_MUTANT, vec3_zero(), 0.0f));
    TEST_CHECK_U32_EQ(ctx, mutant.health, FPS_MUTANT_HP);

    FpsMonster brute;
    TEST_CHECK_OK(ctx, fps_monster_init(&brute, FPS_MONSTER_BRUTE, vec3_zero(), 0.0f));
    TEST_CHECK_U32_EQ(ctx, brute.health, FPS_BRUTE_HP);
}

static void test_fps_monster_ai_case(TestCaseContext *ctx)
{
    FpsMonster monster;
    Vec3 spawn = { .x = 10.0f, .y = 0.0f, .z = 0.0f };
    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, spawn, 0.0f));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t dmg = 0U;
    Vec3 player_pos = { .x = 0.0f, .y = 0.0f, .z = 0.0f };

    TEST_CHECK_OK(ctx, fps_monster_update_ai(&monster, player_pos, FPS_NOISE_SPRINT, TEST_FPS_MONSTER_STEP_DT, &audio, &dmg));
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_CHASE);
    TEST_CHECK_TRUE(ctx, monster.position.x < 10.0f);
}

static void test_fps_monster_damage_case(TestCaseContext *ctx)
{
    FpsMonster monster;
    Vec3 spawn = { .x = 0.0f, .y = 0.0f, .z = 0.0f };
    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, spawn, 0.0f));

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_MONSTER_DMG_50, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, FPS_ZOMBIE_HP - TEST_FPS_MONSTER_DMG_50);
    TEST_CHECK_U32_EQ(ctx, audio, FPS_AUDIO_EVENT_MONSTER_HIT);

    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_MONSTER_DMG_200, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, 0U);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_DEAD);
    TEST_CHECK_FALSE(ctx, monster.is_active);
}

static void test_fps_monster_invalid_case(TestCaseContext *ctx)
{
    uint32_t audio = 0U;
    uint32_t dmg = 0U;
    const char *path = NULL;
    TEST_CHECK_RESULT(ctx, fps_monster_init(NULL, FPS_MONSTER_ZOMBIE, vec3_zero(), 0.0f), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_update_ai(NULL, vec3_zero(), 0.0f, 0.0f, &audio, &dmg), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_apply_damage(NULL, 10U, &audio), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_monster_get_mesh_path(NULL, &path), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_monster_difficulty_and_reaction_speed(TestCaseContext *ctx)
{
    FpsMonster m[FPS_MONSTER_KIND_COUNT];
    for (uint32_t k = 0U; k < FPS_MONSTER_KIND_COUNT; k++) {
        TEST_CHECK_OK(ctx, fps_monster_init(&m[k], k, vec3_zero(), 0.0f));
    }
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_ZOMBIE].health, FPS_ZOMBIE_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_ZOMBIE].damage, FPS_ZOMBIE_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_ZOMBIE].move_speed - FPS_ZOMBIE_SPEED) < 0.01f);

    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_CRAWLER].health, FPS_CRAWLER_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_CRAWLER].damage, FPS_CRAWLER_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_CRAWLER].move_speed - FPS_CRAWLER_SPEED) < 0.01f);

    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_TANK].health, FPS_TANK_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_TANK].damage, FPS_TANK_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_TANK].move_speed - FPS_TANK_SPEED) < 0.01f);

    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_GOLEM].health, FPS_GOLEM_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_GOLEM].damage, FPS_GOLEM_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_GOLEM].move_speed - FPS_GOLEM_SPEED) < 0.01f);

    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_MUTANT].health, FPS_MUTANT_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_MUTANT].damage, FPS_MUTANT_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_MUTANT].move_speed - FPS_MUTANT_SPEED) < 0.01f);

    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_BRUTE].health, FPS_BRUTE_HP);
    TEST_CHECK_U32_EQ(ctx, m[FPS_MONSTER_BRUTE].damage, FPS_BRUTE_DMG);
    TEST_CHECK_TRUE(ctx, fabsf(m[FPS_MONSTER_BRUTE].move_speed - FPS_BRUTE_SPEED) < 0.01f);

    FpsMonster alert_zombie;
    TEST_CHECK_OK(ctx, fps_monster_init(&alert_zombie, FPS_MONSTER_ZOMBIE, vec3_zero(), 0.0f));
    alert_zombie.ai_state = FPS_AI_STATE_ALERT;
    alert_zombie.state_timer = 0.0f;
    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    uint32_t dmg = 0U;
    Vec3 player_far = { .x = 10.0f, .y = 0.0f, .z = 10.0f };
    TEST_CHECK_OK(ctx, fps_monster_update_ai(&alert_zombie, player_far, 0.0f, TEST_FPS_MONSTER_ALERT_STEP, &audio, &dmg));
    TEST_CHECK_U32_EQ(ctx, alert_zombie.ai_state, FPS_AI_STATE_CHASE);
}

static const TestCaseDesc k_fps_monster_cases[] = {
    {TEST_CASE_FPS_MONSTER_INIT, test_fps_monster_init_case},
    {TEST_CASE_FPS_MONSTER_AI, test_fps_monster_ai_case},
    {TEST_CASE_FPS_MONSTER_DAMAGE, test_fps_monster_damage_case},
    {TEST_CASE_FPS_MONSTER_INVALID, test_fps_monster_invalid_case},
    {TEST_CASE_FPS_MONSTER_DIFFICULTY, test_monster_difficulty_and_reaction_speed}
};

static const TestSuiteDesc k_fps_monster_suite = {
    TEST_FPS_MONSTER_SUITE_NAME,
    k_fps_monster_cases,
    sizeof(k_fps_monster_cases) / sizeof(k_fps_monster_cases[0])
};

void test_fps_monster_register_suite(TestRunner *runner)
{
    test_runner_register_suite(runner, &k_fps_monster_suite);
}
