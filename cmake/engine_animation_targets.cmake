add_library(engine_animation STATIC
    src/animation/animation_defs.h
    src/animation/skeleton_pose_defs.h
    src/animation/skeleton_pose.h
    src/animation/skeleton_pose.c
    src/animation/clip_sampler_defs.h
    src/animation/clip_sampler.h
    src/animation/clip_sampler.c
    src/animation/clip_events_defs.h
    src/animation/clip_events.h
    src/animation/clip_events.c
    src/animation/animation_player_defs.h
    src/animation/animation_player.h
    src/animation/animation_player.c
    src/animation/two_bone_ik_defs.h
    src/animation/two_bone_ik.h
    src/animation/two_bone_ik.c
)

add_dependencies(engine_animation compliance_audit)

target_link_libraries(engine_animation
    PUBLIC
        engine_assets
        engine_math
        engine_data
        engine_foundation
    PRIVATE
        engine_strict_c17_flags
)
