# FPS Q04 Training Target Validation

Date: 4 November 2026. Implementation commits: 148ba70, 583e081, d91175a plus final working tree.

## Implemented and verified

- Shared monster spawn pipeline: training target shares monster scheduling and timing; persistent ID is preserved; disabled targets do not spawn; capacity error leaves monster state and generation unchanged.
- Config-driven health: fps_level.cfg defines fps.training_target.health = 500 within validated schema bounds [1, 100000]; zero, negative, and overflow values are rejected; rollback on malformed config is verified.
- Typed scene actor parity: PolygonTarget_30m_SniperC is typed with PersistentId = 17, TrainingTarget role/profile, polygon_target asset, bounds, reach, and enabled flag; verified 1:1 parity between FpsShooterBuilder.cs and fps_shooter_polygon.scene.
- Visual asset separation: polygon_target.mesh3d and polygon_target.tex cooked, registered in fps_assets.manifest, and mounted via VFS; training target visual presentation is separated from zombie models in both GPU and software renderers.
- Atomic scene binding: fps_game_module_bind_scene_json stages hospital from active hospital, validates schema syntax, entity limits, and duplicate IDs; rolls back hospital, actor list, monster count, and generation on failure.
- Concrete identity reset: fps_interaction_focus and fps_interaction_state validate target PersistentId and generation; stale focus markers and mismatched generation resets are rejected; reset advances generation atomically.
- 5-weapon damage acceptance: AK47, P90, Glock, SPAS-12, and Knife hit target and decrement health deterministically; FpsHudEnemyBar reflects role == FPS_MONSTER_ROLE_TRAINING and proportional fill width.
- Zero gameplay side effects: lethal damage sets target dead and inactive without incrementing kill_count or score, without triggering is_victory, and without modifying room door locks.
- Complete reset cycle: target re-engages via interaction with matching ID and generation, resetting health to configured maximum, restoring active state, and advancing generation to invalidate stale interaction latches.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug build: passed with warnings treated as errors.
- Focused game.fps_training_target: 5 cases, 110 assertions, all passed.
- Focused game.fps_game_module: 4 cases, 74 assertions, all passed.
- Focused fps_interaction_focus: 4 cases, 65 assertions, all passed.
- Focused fps_interaction_state: 3 cases, 41 assertions, all passed.
- Focused fps_scene_json: 5 cases, 70 assertions, all passed.
- Focused game.fps_hud_model: 6 cases, 51 assertions, all passed.
- Full CTest suite: 382 suites, 1071 cases, 655962 assertions passed in 14.15 seconds, 0 failures.
- Editor Debug build: passed with 0 warnings and 0 errors.
- Editor executable --self-test: 12/12 passed, exit code 0.
- Standalone engine_app --headless --frames 2 --scene @scenes://fps_shooter_polygon.scene: exit code 0.

## Q04 result

Q04 code/test, runtime/content, and acceptance gates pass. Training target identity, config health, scene binding rollback, 5-weapon damage acceptance, and generation-safe reset are fully verified. Proceed to Q05.
