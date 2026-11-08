#ifndef TESTS_GAME_TEST_FPS_INTERACTION_TUNING_DEFS_H
#define TESTS_GAME_TEST_FPS_INTERACTION_TUNING_DEFS_H

#define TEST_FPS_INTERACTION_TUNING_SUITE "game.fps_interaction_tuning"
#define TEST_FPS_INTERACTION_TUNING_CASE_LOAD "loads_all_required_fields"
#define TEST_FPS_INTERACTION_TUNING_CASE_INVALID "rejects_missing_and_out_of_range_fields"
#define TEST_FPS_INTERACTION_TUNING_CASE_GUARDS "rejects_invalid_arguments"
#define TEST_FPS_INTERACTION_TUNING_CASE_OOM "rolls_back_all_allocation_failures"

#define TEST_FPS_TUNING_SCHEME "config"
#define TEST_FPS_TUNING_PATH "fps_interactions.cfg"
#define TEST_FPS_TACTICAL_FIELDS "\n[fps.tactical]\nshot_interval_seconds = 0.45\nrequired_shots = 3\nhearing_radius = 24.0\nclear_sound_ratio = 0.28\nuncertainty_radius = 4.0\nsearch_seconds = 4.0\nplacement_distance = 3.0\nfragment_seconds = 1.2\nfragment_speed = 2.5\ncrack_gap = 0.035\n"
#define TEST_FPS_TUNING_ENERGY_FIELDS "[fps.energy]\nmaximum = 100.0\nsprint_drain_per_second = 12.0\njump_cost = 8.0\npush_drain_per_second = 6.0\nfast_push_drain_per_second = 12.0\nshove_cost = 12.0\nrecovery_delay_seconds = 2.0\nidle_recovery_per_second = 2.0\nwalk_recovery_per_second = 0.75\nbed_recovery_per_second = 12.5\nbed_settle_seconds = 1.0\nlow_threshold = 25.0\nexhausted_enter = 5.0\nexhausted_exit = 20.0\nminimum_walk_multiplier = 0.65\nmelee_cost = 4.0\nbreath_drain_per_second = 2.0\n"
#define TEST_FPS_TUNING_NEW_FIELDS TEST_FPS_TACTICAL_FIELDS TEST_FPS_TUNING_ENERGY_FIELDS "[fps.throwable]\ngravity = 9.81\ndrag = 0.94\nbounce = 0.42\nfloor_y = 0.08\ngrenade_throw_speed = 9.0\ngrenade_upward_speed = 2.6\ngrenade_fuse_seconds = 2.0\nflash_throw_speed = 7.0\nflash_upward_speed = 2.6\nflash_fuse_seconds = 1.4\ngrenade_radius = 5.5\nflash_radius = 11.0\nflash_seconds = 3.5\nmodel_scale = 0.35\ngrenade_damage = 120\ninitial_grenades = 3\ninitial_flashes = 2\nflash_occluded_factor = 0.20\nflash_facing_weight = 0.60\nmonster_blind_seconds = 4.0\nmonster_blind_speed_factor = 0.35\nmonster_blind_min_falloff = 0.10\ngrenade_light_radius = 12.0\ngrenade_light_seconds = 0.30\ngrenade_shake_amplitude_degrees = 4.5\ngrenade_shake_seconds = 0.40\ngrenade_shake_radius = 10.0\nflash_light_radius = 15.0\nflash_sphere_seconds = 0.25\naudible_radius = 35.0\ngrenade_particle_count = 24\n[fps.pickup]\nreach_distance = 3.0\ncone_half_angle_degrees = 20.0\nforward_offset = 2.0\nlateral_spacing = 0.80\nfloor_y = 0.35\nammo_amount = 30\n[fps.weapon_trick]\nduration_seconds = 0.90\nlift_height = 0.25\nspin_turns = 2.0\nrelax_ratio = 0.12\nlift_ratio = 0.22\nspin_ratio = 0.36\ncatch_ratio = 0.18\nsettle_ratio = 0.12\nwrist_pitch_degrees = 6.0\n"
#define TEST_FPS_TUNING_GURNEY_FIELDS "grab_hold_seconds = 0.25\npush_speed = 1.8\npull_speed = 1.2\nfast_push_speed = 3.2\nturn_degrees_per_second = 70.0\nshove_speed = 4.0\nrolling_deceleration = 1.0\nwheel_sound_radius = 10.0\nimpact_sound_radius = 20.0\nsound_seconds = 0.30\nhide_eye_height = 0.25\ngrab_distance = 1.8\nimpact_distance = 1.2\nbed_bottom_ratio = 0.62\nbed_thickness_ratio = 0.18\nchassis_height_ratio = 0.25\nwheel_radius_ratio = 0.12\nhide_clearance = 0.03\n"
#define TEST_FPS_TUNING_VALID "[fps.magazine]\nlifetime_seconds = 6.0\ngravity = 9.81\ndrag = 0.98\nbounce = 0.35\nfloor_y = 0.05\nray_origin_offset_y = 0.5\nray_max_distance = 5.0\n[fps.hand]\nreach_seconds = 0.10\ngrasp_seconds = 0.08\nmove_leaf_seconds = 0.30\nlocked_jiggle_seconds = 0.18\nrelease_seconds = 0.12\n[fps.gurney]\napproach_seconds = 0.18\nlowering_seconds = 0.26\nrising_seconds = 0.24\n" TEST_FPS_TUNING_GURNEY_FIELDS TEST_FPS_TUNING_NEW_FIELDS
#define TEST_FPS_TUNING_MISSING "[fps.magazine]\nlifetime_seconds = 6.0\n"
#define TEST_FPS_TUNING_INVALID "[fps.magazine]\nlifetime_seconds = -1.0\ngravity = 9.81\ndrag = 0.98\nbounce = 0.35\nfloor_y = 0.05\nray_origin_offset_y = 0.5\nray_max_distance = 5.0\n[fps.hand]\nreach_seconds = 0.10\ngrasp_seconds = 0.08\nmove_leaf_seconds = 0.30\nlocked_jiggle_seconds = 0.18\nrelease_seconds = 0.12\n[fps.gurney]\napproach_seconds = 0.18\nlowering_seconds = 0.26\nrising_seconds = 0.24\n" TEST_FPS_TUNING_GURNEY_FIELDS TEST_FPS_TUNING_NEW_FIELDS

#define TEST_FPS_TUNING_LIFETIME 6.0F
#define TEST_FPS_TUNING_REACH 0.10F
#define TEST_FPS_TUNING_RISE 0.24F
#define TEST_FPS_TUNING_EPSILON 0.001F
#define TEST_FPS_TUNING_OOM_LIMIT 64U

#endif
