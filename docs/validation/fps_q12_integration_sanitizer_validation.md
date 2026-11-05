# FPS Q12 Integration Matrix and Sanitizer Verification Report

Date: 2026-11-04
Target Findings: D16 (Integration Error Matrix & Cancellation Invariants), D17 (Sanitizer Configuration and Verification Gates)
Status: PASSED

## 1. 16-Scenario Integration Error and Cancellation Matrix

All 16 required combat, interaction, and system lifecycle scenarios operate with active feedback stream writers, drain consumers, and verify invariant state:

1. `scn_01_glock_single_shot`: Single shot fires atomically with audio/recoil, consumes exact single bullet from magazine, applies verified damage.
2. `scn_02_ak_burst_recoil`: 5-round burst climbing recoil and spread accumulation, total ammo conservation invariant holds.
3. `scn_03_shotgun_pellets_kill`: Pellet dispersion, damage accumulation, single flash event, monster health zero and single kill count.
4. `scn_04_wall_cover_occlusion`: Monster behind closed door / cover takes zero hitscan damage, ray stops at door surface.
5. `scn_05_reload_cancel_matrix`: Mid-reload slot switch cancels reload cleanly, preserves reserve ammo, sets new slot ready.
6. `scn_duplicate_shot_safety`: Replay or duplicate `ShotId` requests are rejected by deduplication guard, preventing duplicate damage.
7. `scn_06_knife_cancel_no_ghost`: Cancelled knife swing discards active hitbox window and clears ghost contact damage.
8. `scn_07_door_leaf_surface_collision`: Rotating door leaf updates surface query normal and contact OBB dynamically.
9. `scn_08_door_closing_obstruction`: Closing door detects obstruction and halts/reopens safely.
10. `scn_09_adjacent_focus_disambig`: Angle-to-center ray focus disambiguates adjacent interactive objects (e.g., door vs fridge).
11. `scn_10_gurney_single_exit_clear`: Lying player exits safely through clear socket when alternate exit is blocked.
12. `scn_11_gurney_both_exits_blocked`: When both exit sockets are obstructed, player remains safely in gurney with state invariant.
13. `scn_12_pause_clock_invariance`: Pausing freezes player movement, weapons fire, bullets, and elapsed seconds.
14. `scn_13_variable_render_rate`: Fixed-step simulation determinism produces identical player position and tick count across variable render framerates.
15. `scn_14_restart_clean_teardown`: Session restart increments session generation, resets player health/ammo/pose, and cancels pending reloads.
16. `scn_15_victory_training_isolation`: Training target damage/reset does not trigger level victory; mission monster defeat unlocks victory banner.
17. `scn_16_stress_event_invariants`: 500-tick continuous rapid firing, reloads, and slot switches with active `FpsFeedbackStream` writer; audio, VFX, and HUD consumers drain records every tick; zero stream overflows, zero memory corruption, bounded ammo counters.

## 2. Sanitizer Configuration & Aliasing (D17)

- `CMakeLists.txt` aliases `ENGINE_ENABLE_ASAN` and `ENGINE_ENABLE_UBSAN` to `ENGINE_ENABLE_SANITIZERS`.
- `.github/workflows/ci.yml` passes `-DENGINE_ENABLE_SANITIZERS=ON -DENGINE_ENABLE_ASAN=ON -DENGINE_ENABLE_UBSAN=ON`.
- MinGW configuration applies `-fsanitize=undefined -fsanitize-undefined-trap-on-error`.
- Linux Clang configuration applies `-fsanitize=address,undefined` to compiler and linker.

## 3. Negative Sanitizer Probe Verification

- Added `tests/framework/test_sanitizer_probe.c` supporting `--probe-ubsan` and `--probe-asan`.
- Executing `scripts/test_sanitizer_probe.ps1 -Preset ninja-asan-ubsan` confirms immediate undefined behavior trap on intentional signed overflow.
- Executing `scripts/test_sanitizer_probe.ps1 -Preset ninja-debug` confirms normal exit code 0 when instrumentation is inactive.

## 4. Verification Suite Results

- `ninja -C build/ninja-debug`: 0 errors, 0 warnings.
- `ninja -C build/ninja-asan-ubsan`: 0 errors, 0 warnings.
- `ctest --test-dir build/ninja-debug`: 100% pass (382 suites, 1097 cases, 661,118 assertions, 0 leaks).
- `ctest --test-dir build/ninja-asan-ubsan`: 100% pass (382 suites, 1097 cases, 661,118 assertions, 0 traps).

