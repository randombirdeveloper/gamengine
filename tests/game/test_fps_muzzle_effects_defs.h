#ifndef TEST_FPS_MUZZLE_EFFECTS_DEFS_H
#define TEST_FPS_MUZZLE_EFFECTS_DEFS_H

#define TEST_FPS_MUZZLE_EFFECTS_SUITE "fps_muzzle_effects"
#define TEST_FPS_MUZZLE_CASE_SHOT "shot_spawns_tracer_and_flash"
#define TEST_FPS_MUZZLE_CASE_KNIFE "knife_produces_zero_tracer_and_flash"
#define TEST_FPS_MUZZLE_CASE_IMPACT "impact_spawns_material_particles"
#define TEST_FPS_MUZZLE_CASE_OVERFLOW "pool_overflow_wraps_safely"
#define TEST_FPS_MUZZLE_CASE_UPDATE "update_advances_and_expires"
#define TEST_FPS_MUZZLE_CASE_SESSION "session_mismatch_resets_pools"
#define TEST_FPS_MUZZLE_CASE_CONFIG "effects_config_load_and_validation"
#define TEST_FPS_MUZZLE_CASE_EXTRACT "extract_instances_to_render_buffers"
#define TEST_FPS_MUZZLE_CASE_SHOTGUN "shotgun_multi_pellet_distinct_endpoints"
#define TEST_FPS_MUZZLE_CASE_SYNC "sync_muzzle_updates_active_flashes"
#define TEST_FPS_MUZZLE_CASE_RECONSUME "reconsume_sequence_ignored"
#define TEST_FPS_MUZZLE_CASE_INVALID "invalid_arguments"

#define TEST_FPS_EFFECTS_CONFIG_SAMPLE "[fps.effects]\ntracer_speed = 200.0\ntracer_lifetime = 0.2\ntracer_thickness = 0.03\nflash_duration = 0.05\nflash_scale = 0.15\nparticle_lifetime = 0.4\nparticle_gravity = 9.8\n"

#define TEST_FPS_EFFECTS_SHOT_ID_A (101ULL)
#define TEST_FPS_EFFECTS_SHOT_ID_B (102ULL)
#define TEST_FPS_EFFECTS_SEQ_ONE (1ULL)
#define TEST_FPS_EFFECTS_SEQ_TWO (2ULL)
#define TEST_FPS_EFFECTS_PELLET_COUNT (8U)
#define TEST_FPS_EFFECTS_SESSION_ONE (1U)
#define TEST_FPS_EFFECTS_SESSION_TWO (2U)
#define TEST_FPS_EFFECTS_ORIGIN_X (0.15f)
#define TEST_FPS_EFFECTS_ORIGIN_Y (1.45f)
#define TEST_FPS_EFFECTS_ORIGIN_Z (0.5f)
#define TEST_FPS_EFFECTS_END_Z (25.0f)
#define TEST_FPS_EFFECTS_DELTA (0.05f)
#define TEST_FPS_EFFECTS_LONG_DELTA (1.0f)
#define TEST_FPS_EFFECTS_OVERFLOW_COUNT (140U)
#define TEST_FPS_EFFECTS_EPSILON (0.001f)

#endif
