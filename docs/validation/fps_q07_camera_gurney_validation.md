# FPS Q07 Camera and Gurney Socket Parity Validation

Date: 5 November 2026. Implementation milestone Q07 (D12 / R10).

## Implemented and verified

- Authoritative camera single contract (D12): Position, orientation, and projection single authority contract consumed across world render, HUD projection, focus queries, aim ray, and weapon pose resolution. Eliminated parallel yaw/pitch calculations.
- Weapon pose camera orientation authority: FpsWeaponPoseRequest carries Quat camera_orientation consumed directly in fps_weapon_pose_resolve. Overrides raw player yaw/pitch when set; verified in test_camera_authority that shifting player yaw/pitch while preserving camera_orientation yields identical muzzle/arms pose.
- Combat and shot ray camera orientation parity: fps_combat_trace and fps_shot_execute derive ray direction from authoritative camera_orientation rotated by weapon recoil, maintaining exact parity with GPU view projection.
- Gurney socket full TRS transformation (R10): gurney_socket_to_world applies full parent TRS including translation, full rotation (yaw, roll, pitch via Quat rotation), and non-uniform scale.
- Authored entry socket parity (R10): fps_gurney_interaction_start_lie evaluates entry_world strictly from state->profile.entry_offset with full parent TRS; nearest exit never substitutes for authored entry offset; zero offsets are preserved without being treated as missing.
- Authored lying socket (X/Y/Z) parity (R10): fps_gurney_interaction_start_lie and fps_gurney_interaction_step apply local X and Z offsets rotated by gurney yaw/orientation, with Y scaled by parent scale.y; verified in test_authored_sockets under 90-degree rotated, non-uniform scaled gurney.
- Dual exit sockets re-validation on stand request and RISING completion: fps_gurney_interaction_step re-probes candidate exit sockets when rising timer completes; if both primary and secondary exits become obstructed during rise, the player remains lying down without teleporting, healing, or gaining invulnerability.
- Localized unavailable state on blocked exit: fps_interaction_state sets is_available = false with FPS_INTERACT_ACTION_GURNEY_BLOCKED and FPS_INTERACT_REASON_EXIT_BLOCKED when exit blocked; verified in test_fps_gurney_interaction.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with warnings treated as fatal errors (-Werror /WX).
- Focused fps_weapon_pose: 2 cases, 34 assertions, all passed.
- Focused fps_gurney_interaction: 7 cases, 292 assertions, all passed.
- Focused game.fps_gurney_profile: 3 cases, 132 assertions, all passed.
- Focused fps_combat: 2 cases, 23 assertions, all passed.
- Focused game.fps_shot: 8 cases, 68 assertions, all passed.
- Focused game.fps_hud_model: 6 cases, 51 assertions, all passed.
- Focused fps_gpu_draw: 1 case, 22 assertions, all passed.
- Focused fps_game: 15 cases, 200 assertions, all passed.
- Focused fps_interaction_state: 3 cases, 41 assertions, all passed.
- Full CTest suite: 100% tests passed, 0 failures, 0 leaks.
- Editor executable --self-test: 12/12 passed, exit code 0.

## Q07 result

Q07 code, tests, and verification gates pass. Single authoritative camera contract, full parent TRS gurney sockets (entry, lying X/Y/Z, dual exits), and blocked exit re-validation are fully verified. Proceed to Q08.
