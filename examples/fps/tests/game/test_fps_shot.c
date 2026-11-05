#include "game/test_fps_shot.h"
#include <math.h>
#include "core/core_defs.h"
#include "fixtures/fixture_fps_game.h"
#include "framework/test_assertions.h"
#include "game/fps_combat.h"
#include "game/fps_feedback_events_defs.h"
#include "game/fps_game_defs.h"
#include "game/fps_shot.h"
#include "game/fps_weapon_defs.h"
#include "game/test_fps_shot_defs.h"

static void test_muzzle_cover(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->monster_count = FPS_U32_ONE;
    game->player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_SHOT_COVER_PLAYER_Z);
    Vec3 target = vec3_create(FPS_F32_ZERO, FPS_F32_ZERO, TEST_FPS_SHOT_COVER_TARGET_Z);
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, target, FPS_F32_ZERO));
    uint32_t initial_health = game->monsters[FPS_U32_ZERO].health;
    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    game->hospital.doors[FPS_U32_ZERO].is_open = false;
    TEST_CHECK_OK(ctx, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(ctx, result.accepted);
    TEST_CHECK_TRUE(ctx, result.pellet_count > SIZE_ZERO);
    TEST_CHECK_TRUE(ctx, result.damage_count == SIZE_ZERO);
    TEST_CHECK_TRUE(ctx, result.pellet_hits[INDEX_FIRST].surface_hit.hit);
    TEST_CHECK_TRUE(ctx, result.pellet_hits[INDEX_FIRST].surface_hit.surface.kind == FPS_SURFACE_DOOR);
    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].health, initial_health);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_shotgun_pellets(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t sw_audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_SHOTGUN, &sw_audio));
    game->monster_count = FPS_U32_TWO;
    Vec3 pos0 = game->player.position;
    pos0.x += TEST_FPS_SHOT_SPREAD_LEFT;
    pos0.z += TEST_FPS_SHOT_TARGET_DIST;
    Vec3 pos1 = game->player.position;
    pos1.x += TEST_FPS_SHOT_SPREAD_RIGHT;
    pos1.z += TEST_FPS_SHOT_TARGET_DIST;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, pos0, FPS_F32_ZERO));
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ONE], FPS_MONSTER_ZOMBIE, pos1, FPS_F32_ZERO));

    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    TEST_CHECK_OK(ctx, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(ctx, result.accepted);
    uint32_t expected_pellets = game->weapons.settings.weapons[FPS_WEAPON_SHOTGUN].pellet_count;
    TEST_CHECK_U32_EQ(ctx, (uint32_t)result.pellet_count, expected_pellets);
    uint32_t full_damage = game->weapons.settings.weapons[FPS_WEAPON_SHOTGUN].damage * expected_pellets;
    for (size_t i = INDEX_FIRST; i < result.damage_count; i += INDEX_STEP) {
        TEST_CHECK_TRUE(ctx, result.monster_damages[i].total_damage < full_damage);
    }
    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_shot_id_advances(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    TEST_CHECK_U64_EQ(ctx, game->next_shot_id, U64_ONE);

    FpsFeedbackConfig config = {FPS_FEEDBACK_MIN_TICK_EVENTS * TEST_FPS_SHOT_BUFFER_FACTOR, FPS_FEEDBACK_MIN_TICK_EVENTS, FPS_U32_ONE};
    FpsFeedbackStream *stream = NULL;
    TEST_CHECK_OK(ctx, fps_feedback_create(ctx->allocator, &config, &stream));
    FpsFeedbackBatch batch = {U64_ONE, game->session_generation, FPS_FEEDBACK_MIN_TICK_EVENTS};
    FpsFeedbackWriter writer = {0};
    TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));

    FpsGameInput input = {0};
    input.fire = true;
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SHOT_DELTA, &writer));
    TEST_CHECK_U64_EQ(ctx, game->next_shot_id, TEST_FPS_SHOT_ID_TWO);

    game->weapons.slots[game->weapons.active_slot].current_mag = FPS_U32_ZERO;
    batch.tick = TEST_FPS_SHOT_ID_TWO;
    TEST_CHECK_OK(ctx, fps_feedback_begin(stream, &batch, &writer));
    TEST_CHECK_OK(ctx, fps_game_update(game, &input, TEST_FPS_SHOT_DELTA, &writer));
    TEST_CHECK_U64_EQ(ctx, game->next_shot_id, TEST_FPS_SHOT_ID_TWO);

    TEST_CHECK_OK(ctx, fps_feedback_destroy(stream));
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_overflow(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;

    FpsShotResult result = {0};
    result.pellet_capacity = SIZE_ZERO;
    result.damage_capacity = SIZE_ZERO;
    TEST_CHECK_RESULT(ctx, fps_shot_execute(&request, &result), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_invalid_args(TestCaseContext *ctx)
{
    FpsShotRequest request = {0};
    FpsShotResult result = {0};
    TEST_CHECK_RESULT(ctx, fps_shot_execute(NULL, &result), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_shot_execute(&request, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, fps_shot_apply_to_game(NULL, &result, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
}

static void test_knife_no_ray(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    uint32_t sw_audio = FPS_AUDIO_EVENT_NONE;
    TEST_CHECK_OK(ctx, fps_weapon_switch_slot(&game->weapons, FPS_WEAPON_KNIFE, &sw_audio));
    game->monster_count = FPS_U32_ONE;
    Vec3 m_pos = game->player.position;
    m_pos.z += TEST_FPS_SHOT_CLOSE_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, m_pos, FPS_F32_ZERO));
    uint32_t initial_hp = game->monsters[FPS_U32_ZERO].health;

    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    TEST_CHECK_OK(ctx, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(ctx, result.accepted);
    TEST_CHECK_SIZE_EQ(ctx, result.pellet_count, SIZE_ZERO);
    TEST_CHECK_SIZE_EQ(ctx, result.damage_count, SIZE_ZERO);
    TEST_CHECK_U32_EQ(ctx, game->weapons.melee.phase, FPS_MELEE_PHASE_WINDUP);

    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].health, initial_hp);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_replay_guard(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->monster_count = FPS_U32_ONE;
    Vec3 m_pos = game->player.position;
    m_pos.z += TEST_FPS_SHOT_CLOSE_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, m_pos, FPS_F32_ZERO));

    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    TEST_CHECK_OK(ctx, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(ctx, result.accepted);
    TEST_CHECK_TRUE(ctx, result.damage_count > SIZE_ZERO);

    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    uint32_t hp_after_first = game->monsters[FPS_U32_ZERO].health;
    uint32_t score_after_first = game->score;
    uint32_t kills_after_first = game->kill_count;

    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].health, hp_after_first);
    TEST_CHECK_U32_EQ(ctx, game->score, score_after_first);
    TEST_CHECK_U32_EQ(ctx, game->kill_count, kills_after_first);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

static void test_stale_target(TestCaseContext *ctx)
{
    FpsGame *game = NULL;
    TEST_CHECK_OK(ctx, fixture_fps_game_create(ctx->allocator, &game));
    game->monster_count = FPS_U32_ONE;
    Vec3 m_pos = game->player.position;
    m_pos.z += TEST_FPS_SHOT_CLOSE_TARGET_Z;
    TEST_CHECK_OK(ctx, fps_monster_init(&game->monsters[FPS_U32_ZERO], FPS_MONSTER_ZOMBIE, m_pos, FPS_F32_ZERO));
    uint32_t initial_hp = game->monsters[FPS_U32_ZERO].health;

    FpsShotRequest request = {0};
    request.player = &game->player;
    request.weapons = &game->weapons;
    request.hospital = &game->hospital;
    request.monsters = game->monsters;
    request.monster_count = game->monster_count;
    request.shot_id = game->next_shot_id;
    request.elapsed_seconds = game->elapsed_seconds;
    request.session_generation = game->session_generation;
    request.tick = game->tick;

    FpsPelletHit pellets[FPS_WEAPON_MAX_PELLETS];
    FpsDamageAccum damages[FPS_MONSTER_MAX_COUNT];
    FpsShotResult result = {0};
    result.pellet_hits = pellets;
    result.pellet_capacity = FPS_WEAPON_MAX_PELLETS;
    result.monster_damages = damages;
    result.damage_capacity = FPS_MONSTER_MAX_COUNT;

    TEST_CHECK_OK(ctx, fps_shot_execute(&request, &result));
    TEST_CHECK_TRUE(ctx, result.accepted);

    game->monsters[FPS_U32_ZERO].generation = TEST_FPS_SHOT_STALE_GEN;
    TEST_CHECK_OK(ctx, fps_shot_apply_to_game(game, &result, NULL));
    TEST_CHECK_U32_EQ(ctx, game->monsters[FPS_U32_ZERO].health, initial_hp);
    TEST_CHECK_OK(ctx, fps_game_destroy(game));
}

void test_fps_shot_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_FPS_SHOT_CASE_MUZZLE_COVER, test_muzzle_cover},
        {TEST_FPS_SHOT_CASE_PELLETS, test_shotgun_pellets},
        {TEST_FPS_SHOT_CASE_DUPLICATE_ID, test_shot_id_advances},
        {TEST_FPS_SHOT_CASE_OVERFLOW, test_overflow},
        {TEST_FPS_SHOT_CASE_INVALID, test_invalid_args},
        {TEST_FPS_SHOT_CASE_KNIFE_NO_RAY, test_knife_no_ray},
        {TEST_FPS_SHOT_CASE_REPLAY_GUARD, test_replay_guard},
        {TEST_FPS_SHOT_CASE_STALE_TARGET, test_stale_target}
    };
    TestSuiteDesc suite = {TEST_FPS_SHOT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
