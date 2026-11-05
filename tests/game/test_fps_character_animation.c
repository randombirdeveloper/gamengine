#include "game/test_fps_character_animation.h"
#include <string.h>
#include "framework/test_assertions.h"
#include "game/fps_character_animation.h"
#include "fixtures/fixture_fps_game.h"
#include "game/test_fps_character_animation_defs.h"
#include "game/fps_animation_presentation_defs.h"
#include <math.h>
#include "game/test_fps_gpu_fixture.h"
static void test_reload_clock(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fixture_fps_weapon_init(&snapshot.weapons));
    snapshot.weapons.vm_anim.state = FPS_VM_ANIM_STATE_RELOAD;
    snapshot.weapons.vm_anim.duration = FPS_F32_TWO;
    snapshot.weapons.vm_anim.anim_time = FPS_F32_ZERO;
    FpsReloadState *reload = &snapshot.weapons.slots[FPS_WEAPON_AK47].reload;
    reload->elapsed = FPS_F32_HALF;
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    FpsAnimationSample sample = {FPS_CLIP_ARMS_RELOAD, FPS_CLIP_ARMS_IDLE, reload->elapsed, snapshot.elapsed_seconds, false};
    const SkeletonPose *pose = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_sample(view->animation, &sample, &pose));
    size_t bytes = (size_t)pose->joint_count * sizeof(Mat4);
    TEST_CHECK_TRUE(context, memcmp(view->arms_palette, pose->palette_matrices, bytes) == I32_ZERO);
    snapshot.weapons.active_slot = FPS_WEAPON_SHOTGUN;
    reload = &snapshot.weapons.slots[FPS_WEAPON_SHOTGUN].reload;
    reload->reload_type = FPS_RELOAD_TYPE_SHOTGUN_TUBE;
    reload->stage = FPS_RELOAD_STAGE_INSERT;
    reload->timer = TEST_CHARACTER_RELOAD_TIMER;
    reload->elapsed = FPS_F32_TWO;
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    sample.clip = FPS_CLIP_ARMS_RELOAD_TUBE;
    sample.time_seconds = reload->timeline.stages[FPS_RELOAD_STAGE_LOWER] + reload->timer;
    TEST_CHECK_OK(context, fps_animation_presentation_sample(view->animation, &sample, &pose));
    TEST_CHECK_TRUE(context, memcmp(view->arms_palette, pose->palette_matrices, bytes) == I32_ZERO);
    snapshot.weapons.active_slot = FPS_WEAPON_COUNT;
    TEST_CHECK_RESULT(context, fps_character_animation_arms(view, &snapshot), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_characters(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderMonster first = {0};
    first.is_active = true;
    first.animation.anim_state = FPS_MONSTER_ANIM_STATE_CHASE;
    first.animation.anim_time = FPS_F32_HALF;
    FpsRenderMonster second = first;
    second.animation.anim_state = FPS_MONSTER_ANIM_STATE_ATTACK;
    second.animation.anim_time = FPS_F32_HALF;
    bool visible = false;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_TRUE(context, visible);
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &second, U32_ONE, &visible));
    size_t bytes = (size_t)view->zombie_joint_count * sizeof(Mat4);
    TEST_CHECK_TRUE(context, memcmp(view->monster_palettes[U32_ZERO], view->monster_palettes[U32_ONE], bytes) != I32_ZERO);
    first.monster_kind = FPS_MONSTER_CRAWLER;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    Vec3 upright = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    Vec3 crawling = mat4_transform_vec3(view->monster_postures[U32_ZERO], upright);
    TEST_CHECK_TRUE(context, crawling.y < upright.y);
    TEST_CHECK_TRUE(context, crawling.z > upright.z);
    TEST_CHECK_TRUE(context, memcmp(view->monster_palettes[U32_ZERO], view->monster_palettes[U32_ONE], bytes) != I32_ZERO);
    first.monster_kind = FPS_MONSTER_ZOMBIE;
    first.is_active = false;
    first.animation.anim_state = FPS_MONSTER_ANIM_STATE_DEATH;
    first.animation.anim_time = FPS_F32_HALF;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_TRUE(context, visible);
    const AssetSkeletalClip *clip = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_clip(view->animation, FPS_CLIP_NPC_DEATH, &clip));
    first.animation.anim_time = clip->duration_seconds;
    TEST_CHECK_OK(context, fps_character_animation_monster(view, &first, U32_ZERO, &visible));
    TEST_CHECK_FALSE(context, visible);
    TEST_CHECK_RESULT(context, fps_character_animation_monster(view, &first, FPS_MONSTER_MAX_COUNT, &visible), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_character_animation_arms(NULL, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_profile_draw(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    FpsGame *game = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    TEST_CHECK_OK(context, fixture_fps_game_create(context->allocator, &game));
    game->monster_count = U32_ONE;
    Vec3 position = game->player.position;
    position.z += FPS_F32_TWO + FPS_F32_ONE;
    for (uint32_t kind = U32_ZERO; kind < FPS_MONSTER_KIND_COUNT; kind += U32_ONE) {
        TEST_CHECK_OK(context, fps_monster_init(&game->monsters[U32_ZERO], kind, position, FPS_F32_ZERO));
        FpsRenderSnapshot snapshot = {0};
        TEST_CHECK_OK(context, fps_render_snapshot_capture(game, &snapshot));
        TEST_CHECK_OK(context, fps_gpu_view_render(view, &snapshot));
        bool found = false;
        for (uint32_t index = U32_ZERO; index < view->commands.command_count; index += U32_ONE) {
            const RhiCommand *command = &view->commands.commands[index];
            if (command->type != RHI_CMD_PUSH_UNIFORMS || command->as.push_uniforms.size_bytes != sizeof(FpsGpuSkinnedUniforms)) { continue; }
            FpsGpuSkinnedUniforms uniforms = {0};
            memcpy(&uniforms, command->as.push_uniforms.data, sizeof(uniforms));
            FpsMonsterVisualProfile profile = {0};
            TEST_CHECK_OK(context, fps_monster_visuals_get_profile(kind, &profile));
            AABB3 bounds = aabb3_transform(view->skinned_meshes[FPS_SKINNED_SLOT_ZOMBIE].bounds, uniforms.model);
            TEST_CHECK_FLOAT_NEAR(context, bounds.max.y - bounds.min.y, profile.body_height, MATH_EPSILON_F32);
            found = true;
            break;
        }
        TEST_CHECK_TRUE(context, found);
    }
    TEST_CHECK_OK(context, fps_game_destroy(game));
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}
static void test_knife_grip(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fixture_fps_weapon_init(&snapshot.weapons));
    snapshot.weapons.active_slot = FPS_WEAPON_AK47;
    snapshot.weapons.vm_anim.state = FPS_VM_ANIM_STATE_IDLE;
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    Mat4 ak47_palette[SKINNED_MESH_MAX_JOINTS];
    memcpy(ak47_palette, view->arms_palette, sizeof(ak47_palette));
    snapshot.weapons.active_slot = FPS_WEAPON_KNIFE;
    snapshot.weapons.vm_anim.state = FPS_VM_ANIM_STATE_IDLE;
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    size_t bytes = (size_t)view->arms_joint_count * sizeof(Mat4);
    TEST_CHECK_TRUE(context, memcmp(view->arms_palette, ak47_palette, bytes) != I32_ZERO);
    Mat4 knife_idle_palette[SKINNED_MESH_MAX_JOINTS];
    memcpy(knife_idle_palette, view->arms_palette, sizeof(knife_idle_palette));
    FpsAnimationSample sample = {FPS_CLIP_ARMS_KNIFE, FPS_CLIP_ARMS_KNIFE, FPS_F32_ZERO, FPS_F32_ZERO, false};
    const SkeletonPose *knife_pose = NULL;
    TEST_CHECK_OK(context, fps_animation_presentation_sample(view->animation, &sample, &knife_pose));
    TEST_CHECK_TRUE(context, memcmp(knife_idle_palette, knife_pose->palette_matrices, bytes) == I32_ZERO);
    snapshot.weapons.vm_anim.state = FPS_VM_ANIM_STATE_SWING;
    snapshot.weapons.vm_anim.duration = FPS_F32_HALF;
    snapshot.weapons.vm_anim.anim_time = TEST_CHARACTER_SWING_TIME;
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    TEST_CHECK_TRUE(context, memcmp(view->arms_palette, knife_idle_palette, bytes) != I32_ZERO);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_hand_ik(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fixture_fps_weapon_init(&snapshot.weapons));
    snapshot.player.position = vec3_create(FPS_F32_ZERO, FPS_F32_ONE, FPS_F32_ZERO);
    snapshot.player.current_eye_height = FPS_F32_ONE + FPS_F32_HALF;
    snapshot.camera_orientation = quat_identity();
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    Mat4 baseline_palette[SKINNED_MESH_MAX_JOINTS];
    memcpy(baseline_palette, view->arms_palette, sizeof(baseline_palette));
    snapshot.hand_interaction.has_active_target = true;
    snapshot.hand_interaction.phase = FPS_HAND_PHASE_GRASPING;
    snapshot.hand_interaction.phase_timer = TEST_CHARACTER_HAND_TIMER;
    snapshot.hand_interaction.phase_duration = FPS_F32_HALF;
    snapshot.hand_interaction.ik_weight = FPS_F32_ONE;
    snapshot.hand_interaction.handle_world_target = vec3_create(FPS_F32_HALF, FPS_F32_ONE + FPS_F32_HALF, FPS_F32_ONE);
    snapshot.hand_interaction.handle_world_rotation = quat_identity();
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    size_t bytes = (size_t)view->arms_joint_count * sizeof(Mat4);
    TEST_CHECK_TRUE(context, memcmp(view->arms_palette, baseline_palette, bytes) != I32_ZERO);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}

static void test_arms_sockets(TestCaseContext *context)
{
    TestFpsGpuFixture fixture = {0};
    TEST_CHECK_OK(context, test_fps_gpu_fixture_init(&fixture, context->allocator));
    FpsGpuView *view = NULL;
    TEST_CHECK_OK(context, fps_gpu_view_create(context->allocator, &fixture.device, &fixture.vfs, &view));
    FpsRenderSnapshot snapshot = {0};
    TEST_CHECK_OK(context, fixture_fps_weapon_init(&snapshot.weapons));
    TEST_CHECK_OK(context, fps_character_animation_arms(view, &snapshot));
    Mat4 muzzle = mat4_zero();
    Mat4 grip = mat4_zero();
    Mat4 magwell = mat4_zero();
    TEST_CHECK_OK(context, fps_animation_presentation_arms_socket(view->animation, FPS_ARMS_SOCKET_MUZZLE, &muzzle));
    TEST_CHECK_OK(context, fps_animation_presentation_arms_socket(view->animation, FPS_ARMS_SOCKET_GRIP, &grip));
    TEST_CHECK_OK(context, fps_animation_presentation_arms_socket(view->animation, FPS_ARMS_SOCKET_MAGWELL, &magwell));
    TEST_CHECK_TRUE(context, isfinite(muzzle.m[MAT4_IDX_0]) && isfinite(muzzle.m[MAT4_IDX_12]));
    TEST_CHECK_TRUE(context, isfinite(grip.m[MAT4_IDX_0]) && isfinite(grip.m[MAT4_IDX_12]));
    TEST_CHECK_TRUE(context, isfinite(magwell.m[MAT4_IDX_0]) && isfinite(magwell.m[MAT4_IDX_12]));
    TEST_CHECK_RESULT(context, fps_animation_presentation_arms_socket(NULL, FPS_ARMS_SOCKET_GRIP, &grip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, fps_animation_presentation_arms_socket(view->animation, FPS_ARMS_SOCKET_GRIP, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, fps_gpu_view_destroy(view));
    test_fps_gpu_fixture_cleanup(&fixture);
}

void test_fps_character_animation_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_CHARACTER_ANIMATION_RELOAD, test_reload_clock},
        {TEST_CHARACTER_ANIMATION_CASE, test_characters},
        {TEST_CHARACTER_ANIMATION_DRAW, test_profile_draw},
        {TEST_CHARACTER_ANIMATION_KNIFE, test_knife_grip},
        {TEST_CHARACTER_ANIMATION_HAND_IK, test_hand_ik},
        {TEST_CHARACTER_ANIMATION_SOCKETS, test_arms_sockets}
    };
    TestSuiteDesc suite = {TEST_CHARACTER_ANIMATION_SUITE, cases, sizeof(cases) / sizeof(cases[U32_ZERO])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
