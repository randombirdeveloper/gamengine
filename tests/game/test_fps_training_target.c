#include "game/test_fps_training_target.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_monster_defs.h"
#include "game/fps_training_target.h"
#include "game/test_fps_training_target_defs.h"

static void test_training_target_lifecycle(TestCaseContext *ctx)
{
    FpsMonster monster = {0};
    Vec3 pos = vec3_create(TEST_FPS_TARGET_SPAWN_X, TEST_FPS_TARGET_SPAWN_Y, TEST_FPS_TARGET_SPAWN_Z);
    TEST_CHECK_OK(ctx, fps_training_target_init(&monster, pos, TEST_FPS_TARGET_CUSTOM_HP));
    TEST_CHECK_U32_EQ(ctx, monster.role, FPS_MONSTER_ROLE_TRAINING);
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_U32_EQ(ctx, monster.max_health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.attack_duration > FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.hit_duration > FPS_F32_ZERO);

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_TARGET_DAMAGE, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP - TEST_FPS_TARGET_DAMAGE);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_OK(ctx, fps_training_target_step(&monster, TEST_FPS_TARGET_DELTA_TIME));
    TEST_CHECK_U32_EQ(ctx, monster.anim_ctrl.anim_state, FPS_MONSTER_ANIM_STATE_HIT);
    TEST_CHECK_TRUE(ctx, monster.anim_ctrl.anim_time > FPS_F32_ZERO);
    TEST_CHECK_OK(ctx, fps_training_target_step(&monster, monster.anim_ctrl.hit_duration));
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);

    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&monster, TEST_FPS_TARGET_LETHAL_DAMAGE, &audio));
    TEST_CHECK_U32_EQ(ctx, monster.health, FPS_U32_ZERO);
    TEST_CHECK_TRUE(ctx, !monster.is_active);

    uint32_t generation = monster.generation;
    TEST_CHECK_OK(ctx, fps_training_target_reset(&monster));
    TEST_CHECK_TRUE(ctx, monster.generation != generation);
    TEST_CHECK_U32_EQ(ctx, monster.anim_ctrl.anim_state, FPS_MONSTER_ANIM_STATE_IDLE);
    TEST_CHECK_FALSE(ctx, monster.anim_ctrl.death_registered);
    TEST_CHECK_U32_EQ(ctx, monster.health, TEST_FPS_TARGET_CUSTOM_HP);
    TEST_CHECK_TRUE(ctx, monster.is_active);
    TEST_CHECK_U32_EQ(ctx, monster.ai_state, FPS_AI_STATE_IDLE);
}

static void test_training_kill_does_not_affect_victory(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    Vec3 mission_pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_TARGET_SPAWN_Z);
    Vec3 target_pos = vec3_create(TEST_FPS_TARGET_SPAWN_X, FPS_F32_ZERO, TEST_FPS_TARGET_SPAWN_Z);

    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, mission_pos, FPS_F32_ZERO));
    game->monsters[FPS_U32_ZERO].health = TEST_FPS_TARGET_LOW_HP;
    game->monsters[FPS_U32_ZERO].max_health = TEST_FPS_TARGET_LOW_HP;

    TEST_CHECK_OK(ctx, fps_training_target_init(&game->monsters[FPS_U32_ONE], target_pos, TEST_FPS_TARGET_CUSTOM_HP));
    game->monster_count = FPS_U32_TWO;

    uint32_t audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&game->monsters[FPS_U32_ONE], TEST_FPS_TARGET_OVERKILL, &audio));
    TEST_CHECK_TRUE(ctx, !game->monsters[FPS_U32_ONE].is_active);

    FpsGameInput input = {0};
    input.switch_slot = game->weapons.active_slot;
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].anim_ctrl.anim_time > FPS_F32_ZERO);
    TEST_CHECK_TRUE(ctx, !game->is_victory);
    TEST_CHECK_U32_EQ(ctx, game->kill_count, FPS_U32_ZERO);

    TEST_CHECK_OK(ctx, fps_training_target_reset(&game->monsters[FPS_U32_ONE]));
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].is_active);

    TEST_CHECK_OK(ctx, fps_monster_apply_damage(&game->monsters[FPS_U32_ZERO], TEST_FPS_TARGET_OVERKILL, &audio));
    TEST_CHECK_TRUE(ctx, !game->monsters[FPS_U32_ZERO].is_active);

    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_TARGET_DELTA_TIME, NULL));
    TEST_CHECK_TRUE(ctx, game->is_victory);
    TEST_CHECK_TRUE(ctx, game->monsters[FPS_U32_ONE].is_active);

    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_training_target_invalid_args(TestCaseContext *ctx)
{
    FpsMonster monster = {0};
    Vec3 pos = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, FPS_F32_ZERO);
    TEST_CHECK_RESULT(ctx, fps_training_target_init(NULL, pos, TEST_FPS_TARGET_CUSTOM_HP), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_init(&monster, pos, FPS_U32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_reset(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_step(NULL, FPS_F32_ZERO), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_training_target_step(&monster, NAN), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_OK(ctx, fps_monster_init(&monster, FPS_MONSTER_ZOMBIE, pos, FPS_F32_ZERO));
    TEST_CHECK_RESULT(ctx, fps_training_target_reset(&monster), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

void test_fps_training_target_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_TARGET_CASE_LIFECYCLE, test_training_target_lifecycle},
        {TEST_FPS_TARGET_CASE_VICTORY, test_training_kill_does_not_affect_victory},
        {TEST_FPS_TARGET_CASE_INVALID, test_training_target_invalid_args}
    };
    TestSuiteDesc suite = {TEST_FPS_TRAINING_TARGET_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
