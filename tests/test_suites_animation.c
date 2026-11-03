#include "test_suites_animation.h"
#include "animation/test_skeleton_pose.h"
#include "animation/test_clip_sampler.h"
#include "animation/test_clip_events.h"
#include "animation/test_animation_player.h"
#include "animation/test_two_bone_ik.h"

void test_suites_animation_register(TestRunner *runner)
{
    test_skeleton_pose_register_suite(runner);
    test_clip_sampler_register_suite(runner);
    test_clip_events_register_suite(runner);
    test_animation_player_register_suite(runner);
    test_two_bone_ik_register_suite(runner);
}
