#ifndef TESTS_TEST_FPS_WEAPON_DEFS_H
#define TESTS_TEST_FPS_WEAPON_DEFS_H

#define TEST_FPS_WEAPON_SUITE_NAME "fps_weapon"
#define TEST_CASE_FPS_WEAPON_INIT "init_and_slots"
#define TEST_CASE_FPS_WEAPON_FIRE "firing_and_ammo"
#define TEST_CASE_FPS_WEAPON_KNIFE "knife_and_backstab"
#define TEST_CASE_FPS_WEAPON_RELOAD "reload_cycle"
#define TEST_CASE_FPS_WEAPON_INVALID "invalid_guards"
#define TEST_CASE_FPS_WEAPON_RELOAD_LEDGER "reload_overflow_is_atomic"
#define TEST_CASE_FPS_WEAPON_RELOAD_SEAT "reload_seat_commits_once"
#define TEST_CASE_FPS_WEAPON_RELOAD_RESTART "reload_duplicate_start_preserves_progress"
#define TEST_CASE_FPS_WEAPON_UPDATE_EVENTS "update_events_audio_and_mag_drop"
#define TEST_FPS_RELOAD_HALF_MAG 15U
#define TEST_FPS_RELOAD_BEFORE_SEAT 1.26f
#define TEST_FPS_RELOAD_SEAT_STEP 0.30f
#define TEST_FPS_RELOAD_OVERFLOW_STEP 0.50f

#define TEST_FPS_WEAPON_DISTANCE (10.0F)
#define TEST_FPS_KNIFE_DISTANCE (1.5F)

#endif
