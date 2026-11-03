target_sources(engine_test_runner PRIVATE
    tests/animation/test_skeleton_pose_defs.h
    tests/animation/test_skeleton_pose.h
    tests/animation/test_skeleton_pose.c
    tests/animation/test_clip_sampler_defs.h
    tests/animation/test_clip_sampler.h
    tests/animation/test_clip_sampler.c
    tests/animation/test_clip_events_defs.h
    tests/animation/test_clip_events.h
    tests/animation/test_clip_events.c
    tests/animation/test_animation_player_defs.h
    tests/animation/test_animation_player.h
    tests/animation/test_animation_player.c
    tests/animation/test_two_bone_ik_defs.h
    tests/animation/test_two_bone_ik.h
    tests/animation/test_two_bone_ik.c
    tests/test_suites_animation.h
    tests/test_suites_animation.c
)

target_link_libraries(engine_test_runner
    PRIVATE
        engine_animation
)
