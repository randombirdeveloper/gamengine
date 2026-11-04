# FPS Q06 Visible Hand and Knife Rig Contract Validation

Date: 4 November 2026. Implementation milestone Q06 (D07, D09 / R05, R09).

## Implemented and verified

- Weapon-specific knife grip (D07): fps_character_animation_arms selects FPS_CLIP_ARMS_KNIFE at rest (time 0) during idle rather than generic two-handed rifle idle; swinging advances through windup, active strike, and recovery phases; test_knife_grip verifies palette delta between AK47 rifle grip, knife idle rest grip, and active swing pose.
- Hand interaction snapshot pipeline (D09): FpsRenderHandInteraction is carried in FpsRenderSnapshot containing phase, target_kind, target_index, target_generation, phase_timer, phase_duration, ik_weight, handle_world_target, handle_world_rotation, ik_result, has_active_target, and grasp_latched.
- Dedicated reach and grasp animation clips (D09): fps_character_animation_arms selects FPS_CLIP_ARMS_REACH during reaching/releasing and FPS_CLIP_ARMS_GRASP during grasping, moving leaf, and locked jiggle.
- Arm skeletal IK solve and palette blending (D09): fps_animation_presentation_solve_arms_ik extracts the left arm bone chain (upperarm.l, forearm_IK.l, hand.l) from the sampled pose, converts handle_world_target into arms model space via inverted arms transform, solves two_bone_ik with downward/outward pole vector, applies rotations via two_bone_ik_apply_to_pose, and updates palette matrices directly into view->arms_palette; verified in test_hand_ik with active door handle target.
- Rig socket evaluation (D07, D09): fps_animation_presentation_arms_socket exposes authored muzzle, grip, and magwell socket transforms from the sampled skeletal pose; verified finite transforms in test_arms_sockets.
- Orientation-derived door axis (D09): removed ad-hoc door index checks (door_index == 0 || door_index == 2); door along_x is evaluated from door->yaw_degrees via fmodf and right-angle threshold across fps_hand_interaction and fps_hinged_object; select_open_direction verified from east and west for 90-degree rotated doors.
- Strict contact-timed leaf movement (D09): verified in test_fps_hand_interaction that reaching phase latches grasp without triggering door motion; door motion begins strictly in MOVING_LEAF phase after grasp is latched.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with warnings treated as fatal errors (-Werror /WX).
- Focused fps_character_animation: 6 cases, 81 assertions, all passed.
- Focused fps_hand_interaction: 6 cases, 129 assertions, all passed.
- Focused fps_hinged_object: 4 cases, 77 assertions, all passed.
- Focused fps_render_snapshot: 1 case, 15 assertions, all passed.
- Focused fps_gpu_draw: 1 case, 22 assertions, all passed.
- Focused fps_weapon_pose: 1 case, 25 assertions, all passed.
- Full CTest suite: 382 suites, 1074 cases, 100% tests passed, 0 failures, 0 leaks.
- Editor Debug build: passed with 0 warnings and 0 errors.
- Editor executable --self-test: 12/12 passed, exit code 0.

## Q06 result

Q06 code, tests, and verification gates pass. Visible hand contact IK, knife grip selection, animated rig sockets, and orientation-derived door interaction are fully verified. Proceed to Q07.
