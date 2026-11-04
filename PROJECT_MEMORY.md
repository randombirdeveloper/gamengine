# Game Engine Project Memory Bank
## FPS Gap Closure R00–R18 Progress — 2026-11-04
- Active mandate: execute corrective packages R00–R18 in strict order, adhering to ISO C17, zero comments, <= 300 lines, Allocator injection, verified tests, and atomic Conventional Commits.
- Ledger: [docs/validation/fps_gap_closure_progress.md](docs/validation/fps_gap_closure_progress.md); audit base: [docs/validation/fps_plan_audit_2026-11-04.md](docs/validation/fps_plan_audit_2026-11-04.md).
- R00 completed: acceptance gates reopened across U00/U33–U35 under F19–F21; reproducible variant 6 offscreen snapshot hash verified (`3F66C03D1C6DF77CBB6E0DBBA32D99615B7D64AD3C752FA6BD1FC9CE6FA998B0`); binary, scene, and config SHA256 cataloged; R01–R18 rows established.
- R01 completed: text widget index propagation and shadow index fixed in fps_ui_renderer; build helpers made fallible with error propagation; regression test validates text widgets, font binding and shaped quads; variant 6 offscreen snapshot captures visible HP/ammo/stance text with 3512 modified HUD pixels (docs/screenshots/fps_plan_audit_r01.png, BMP SHA256 9D5D858930855BEB6E05FCD7A6BA4000B8CAA1DCA3EDDC74E8758738614F6D7A).
- R02 completed: knife fire decoupled from firearm raycasts (0 pellets/damage produced on fire frame, starts melee windup); shot commit made atomic (ammo/fire timer/recoil committed only after all queries succeed); unified damage application in fps_combat_apply_damage routing melee and firearm hits through single authority; duplicate shot result replay protection (last_applied_shot_id / last_applied_attack_id) and target/session generation validation; seeded spread uniformly applied to all pellets including index 0. Test metrics: 362 suites, 976 cases, 610,783 assertions.
- R03 completed: unified scenario feedback dispatch across audio, VFX (muzzle effects, impact pool), and HUD damage models; fps_gpu_view_reset added to clear effects/decals/hud on restart without heap leaks; fps_scenario_run accepts FpsScenarioContext to feed presentation during replay; test_scenario_presentation verifies event digestion and clean reset across frames. Test metrics: 362 suites, 977 cases, 610,806 assertions.
- R04 completed: decal_pass and tracer_pass decoupled from game domain into pure POD instance lists (GpuObjectUniforms3D, DecalPassInstance, TracerPassInstances); real config loading and schema validation enforced for fps_effects.cfg without NULL fallbacks; dropped_magazines pool migrated from FpsWeaponInventory gameplay state to FpsGpuView presentation ownership. Test metrics: 362 suites, 980 cases, 610,980 assertions.
- R05 source rig repair f1f557f: actual 49-bone arms (3438v/17328i) and 18-bone NPC (4843v/23826i), original hierarchy/inverse binds/sockets, native source weights first, explicit 82-group retarget for six missing NPC vertex weights, welded coincident skin seams (672 NPC / 14 arms vertices), 13 baked clip profiles. Repeat cook hashes match; missing source bone fails before production publication. GLSL/SPIR-V use 64 joints; RHI inline uniform bound is 4352 bytes. Source evidence: docs/validation/fps_source_rig_validation.md.
- R06 animation: per-NPC palettes and arms sample AnimationPlayer/SkeletonPose from snapshot clocks without render events; cached bind locals reconstruct real inverse-bind hierarchies. Required skeletal resources and mesh/skeleton joint mismatches fail initialization. Native frames: fps_r06_source_rig.png and fps_r06_crawler.png under docs/screenshots.
- R06 navigation: bounded A* over passable portals/room centers/furniture corners, swept collision edge checks, explicit cached no-path and stopped CHASE movement, revision/target/stuck invalidation, validated fps_level.cfg parameters including a round-robin query budget. Details: docs/validation/fps_r06_navigation_validation.md. Agent-radius clearance and query-budget fairness are tested; performance still needs R17 route measurement.
- R06 state: acquired attack/hit/death clip timings survive restart and shared fps_monster_spawn initialization; generation changes on reuse/reset; HIT recovers; training hit/death clocks progress without mission scoring or chase; model dimensions, combat bounds and HUD head anchors share per-kind profiles; bars anchor at body tops instead of eye level.
- R06 presentation: configured low crawler posture with death fade and matching culling; typed actor-kind/pitch/training scenario fields; production asset manifest shared by GPU fixtures. Terminal death clocks clamp to clip duration; living despawns do not become death ghosts. Native module callback and scenario terminal tick handling repaired, beyond the direct game-step tests.
- Validation detail and observed red regressions: docs/validation/fps_r06_animation_validation.md. Full Debug after terminal integration: 369 suites, 1004 cases, 642864 assertions; all passing, compliance 0. New runtime modules retain explicit CMake and paired suites; OOM sweep bound 2048 reaches completion.
- R06 scripted native motion evidence: scripts/capture_fps_character_motion.ps1 produces 50 PNG frames and five timed looping GIFs (walk/attack/hit/death/crawler), with per-frame scenario configs and executable/source/config/asset/shader SHA256 catalogs. Evidence index: docs/validation/fps_r06_motion_validation.md. Selected GPU is unreported; this is not normal runtime video/audio acceptance.
- R07 completed: detachable magazine parts, socket-based ejection (`pose.magwell`), weapon-grip mag rendering (`pose.grip`), downward raycast collision with `FpsHospital` floor in `fps_magazine_props`, `FPS_FEEDBACK_MAGAZINE_DROP` event delivery, multi-marker stage audio feedback via `fps_weapon_update_events`, and zero memory leaks. Full Debug: 370 suites / 1013 cases / 650524 assertions; compliance 0.
- Next active package: R08 (F09/F10), scene interaction profiles and playable scene actors (training target, fridge, gurney).
- R07 ledger substep: reload update now propagates errors; Remove overflow leaves slot state/ammo unchanged, Seat completion owns magazine insertion/transfer, duplicate starts preserve progress, absent-mag retries do not spawn another old magazine. Three observed red inventory regressions repaired; validation: docs/validation/fps_r07_reload_validation.md. Parts/audio remain open.
- R07 marker substep: required magazine/tube timelines acquired from source clips through AssetRegistry; unique/ordered/finite markers and OOM rollback validated. Removed header stage durations; explicit fixture timelines. One simulation cursor drives viewmodel and sampled palettes, with repeated tube-shell pose intervals. Fourteen source clips now cook reproducibly. Final Debug: 370 suites / 1011 cases / 650500 assertions; native reload snapshot and dirty-build hashes recorded in docs/validation/fps_r07_marker_timeline.json.
- R07 parts substep: detachable magazine parts, socket-based ejection (`pose.magwell`), weapon-grip mag rendering (`pose.grip`), downward raycast collision with `FpsHospital` floor in `fps_magazine_props`, `FPS_FEEDBACK_MAGAZINE_DROP` event delivery, multi-marker stage audio feedback via `fps_weapon_update_events`, and zero memory leaks. Full Debug: 370 suites / 1013 cases / 650524 assertions; compliance 0.
- R08 completed: scene serialization and native runtime parity (F09/F10); scientific notation exponent parsing (`e/E`, `+/-`), escaped string quote parsing (`\"`), nested `"Children"` boundary isolation (`fps_scene_json_entity_own_len`), duplicate entity ID rejection (`ENGINE_RESULT_ERR_ALREADY_EXISTS`), full Hinge and Gurney explicit component properties parsed into ECS; `TrainingTarget` interactable role recognized; `fps_scene_bindings_apply_to_hospital` stores `FPS_INTERACTABLE_ROLE_TRAINING_TARGET` props; `fps_game_spawn_monsters` instantiates `fps_training_target_init` with `FPS_MONSTER_ROLE_TRAINING` without impacting mission kills or score; `data/scenes/fps_shooter_polygon.scene` updated with Entity 17 (TrainingTarget), Entity 30 (HospitalFridge_Reception), and Entity 31 (HospitalGurney_Reception); `fps_scene_json_scanner` factored out into modular SRP 1:1 pair with dedicated tests. Full Debug: 371 suites / 1016 cases / 650545 assertions; compliance 0.
- R09 completed: hinged object contact and visible hand interaction (F07); leaf remains stationary during reaching phase and only moves on transition from grasping to moving leaf; target handle position tracked dynamically throughout grasp and leaf movement; viewmodel weapon lowering weight integrated into `fps_weapon_pose_resolve` lowering position and pitch during interaction and gurney states; fridge contact and open sequence verified in dedicated tests. Full Debug: 371 suites / 1017 cases / 650576 assertions; compliance 0.
- R10 completed: authoritative camera orientation and safe viewmodel transitions (F08); `camera_orientation` quaternion computed and stored in `FpsRenderSnapshot` for both active gurney and standard standing/crouching poses; `fps_gpu_camera_matrix_from_pose` and `fps_gpu_camera_matrix_snapshot` unify world and HUD projection view matrices around single orientation; scene gurney profiles (entry/lying/exit offsets, look yaw, clamping angles) parsed and loaded; rotated/scaled gurney OBB transforms verified; rising exit obstruction check safely reverts to lying if both exits are blocked; viewmodel lower weight smoothly interpolates during approach/lowering/lying/rising without snapping or presentation conflicts. Test metrics: 371 suites, 1019 cases, 650,711 assertions (0 failures, 0 leaked bytes).
- R11 completed: batched muzzle sprites and hit-accurate tracer ribbons (F12/F22); `fps_shot` emits feedback per pellet with true hit endpoint (`hit->surface_hit.position`) matching impact event locations instead of fabricated full-range ray; shotgun fires multiple pellets spawning distinct tracers with 1 muzzle flash per shot; `make_oriented_ribbon` in `tracer_pass` builds camera-facing ribbon matrices for beams from any viewpoint; `make_billboard_quad` builds camera-facing quads for flashes and particles; authored muzzle flash texture sprite (`fps_muzzle_flash.tex`) registered in manifest and bound to flash draws; generic POD inputs preserved in renderer pass. Test metrics: 371 suites, 1020 cases, 651,039 assertions (0 failures, 0 leaked bytes).
- R12 completed: shaded and clipped material-aware recessed impact decals (F13/F22); authored concrete, metal, wood, and flesh albedo-alpha and normal-height decal textures cooked and registered in fps_assets.manifest; local face polygon clipping in fps_decal_geometry prevents quad overhangs across door openings and prop boundaries; nonuniform scale inverse-transpose normal transformation ensures accurate surface normals; DecalPassInstance carries local hit, material slot, receiver ID/generation/session, and tangent frame; DecalPassContext binds material albedos and normals dynamically; verified with 372 suites, 1026 cases, 653,529 assertions (0 failures, 0 leaked bytes).
- R13 completed: connected localized menus typography and frame-clock feedback (F14/F15); added 17 new EN/TR locale keys under [fps.ui], mapped all 42 keys via FpsHudTexts enum IDs without magic strings; UiWidget and UiCanvasPass scaled glyph quads and bounding boxes via text_scale; dynamic action key prompts resolved via InputActionMap and input_binding_prompt_get; FpsHudTexts supplied to menu screens and HUD widgets; HUD widgets factored out into modular fps_ui_hud_widgets component (204 lines); real delta_time fed to fps_ui_renderer_prepare and fps_ui_feedback_update; feedback hit/kill markers and damage vignette flash driven by frame clock; menu keyboard (arrows, return, space) and mouse click/navigation connected in fps_input with preferences persistence; test metrics: 373 suites, 1029 cases, 653,778 assertions (0 failures, 0 leaked bytes).
- Next active package: R14 (F16/F22), UI zero-heap & bounded text shaping.
- R06 evidence JSON and capture tool are marked `-text` in .gitattributes so Git newline conversion cannot invalidate their recorded byte hashes after checkout.
## FPS Implementation Audit — 2026-11-04
- Active request: audit the implemented FPS plan and create a corrective implementation plan; gameplay fixes are not part of this turn.
- Reviewed commit 747e620; initial worktree clean. Compliance and Debug Ninja/CTest pass: 362 suites, 973 cases, 610726 assertions.
- Audit: [22 findings](docs/validation/fps_plan_audit_2026-11-04.md), [machine-readable evidence](docs/validation/fps_plan_audit_2026-11-04.json), [native GPU capture](docs/screenshots/fps_plan_audit_2026-11-04.png).
- Critical findings: native HUD text passes NULL required widget outputs; shipped skeletal arms/zombie each contain three vertices; runtime palettes remain identity; knife ray damage coexists with active-contact melee and shot transaction/result replay guards need repair.
- Further gaps: reload magazine/IK/camera presentation, scene field fidelity and missing playable training/fridge instances, VFX hit endpoint and recessed materials, UI locale/menu/clock/config and latent shaping allocations.
- U33 evidence establishes BMP integrity/mock PCM, not motion/device-audio acceptance. U34 report is 2s warmup + 6s spawn_rotation x3 with unavailable GPU/heap counters, not full-route acceptance.
- Corrective plan: [13_fps_gap_closure_plan.md](docs/plan/13_fps_gap_closure_plan.md) with four detailed guides, R00–R18. Packages remain open; historical U completion claims below are superseded by this audit for final acceptance.
## FPS U00–U35 Historical Implementation — 2026-11-03/04
- Original runbook: [docs/plan/12_fps_implementation_guide.md](docs/plan/12_fps_implementation_guide.md); historical progress: [docs/validation/fps_polish_progress.md](docs/validation/fps_polish_progress.md).
- U00 baseline recorded at 2a08a89: Debug/Release 310 suites, 777 cases, 593377 assertions; native GPU snapshot, asset/audio/config hashes and three 60-second spawn-rotation performance runs. This does not establish full-route or animation/audio listening acceptance.
- U01 partitions FPS source/test registration into runtime/combat/world/view source lists and paired suite aggregators; engine_game/engine_test_runner targets are preserved.
- U02 restores one-shot playback with checked Handle outputs, first-error propagation, mandatory WAV loading and tracked voice teardown in fps_audio_playback. Regression test first failed on zero voices/PCM, then passed. Actual device listening remains unverified.
- U03: fps_weapons.cfg contains required validated profiles; game/weapon creation requires explicit settings. Tests share fixture_fps_game. Audio acquires fps_audio.manifest clips, reads validated gains, resamples/downmixes once to the actual output rate and releases decoded assets. Added audio_clip_convert, fps_weapon_settings and lifecycle/bootstrap module tests with OOM sweeps. Debug: 316 suites, 787 cases, 594858 assertions. Native GPU snapshot passes.
- FpsGameInput and typed weapon fire request/result replace oversized positional APIs; action-driven input binding remains U04. Platform targets moved into engine_platform_targets.cmake.
- U04 drives fixed-step gameplay and pause/locale/restart through configured actions, caches action IDs and resolves localized binding labels after rebinding. Axes now return Vec3; binding state evaluation is shared. Added schema/edge/rebind/locale/OOM tests. Gameplay key callbacks only enqueue simulation actions in isolated headless fixtures.
- U05 replaces queued_audio_events/poll with a module-owned bounded RingBuffer stream. Game update takes a borrowed writer; Audio/VFX/HUD cursors independently acknowledge records. Explicit tick/session/sequence and preflight capacity checks reject stale writers before gameplay changes. Required fps_effects.cfg feedback budget; wrap, slow consumer, reset, no-double-render-audio and OOM tests pass.
- U06: FpsRenderSnapshot replaces full previous/render game copies; hospital drops unused string pointers, NPC presentation strips AI state, generation/session guards prevent interpolation across respawn/restart. GPU/software/capture consume POD snapshots. Lifecycle/backend failure and snapshot isolation tests pass.
- U07: fps_scenario validates external pose/target/timing/actions config, runs fixed-tick gameplay with feedback and returns POD capture/event digest. GPU variants 6-8 reuse it; visual validation includes scenarios and config/build hashes. Repeat/OOM tests pass; 322 suites/796 cases.
- U08: fps_surface_query is the geometry authority; records identify floor/ceiling/wall/door/prop with stable semantic IDs, material, transform and masks. Hospital AABB compatibility serves movement; detailed ray queries use local prop OBB and contact normals. GPU removes dimension-based door inference and prop-count subtraction. Full tests pass.
- U09: Textured static materials (mesh3d + tex), authored weapon sockets (muzzle, grip, magwell) via fps_weapon_pose, shader vertex layout with normal and UV, and MockRHI asset upload tests pass. Native GPU visual validation passed across 24 variants/resolutions. 324 suites, 798 cases, 606943 assertions.
- U10: Muzzle-aware hit resolution, per-pellet spread and damage accumulation, cover ray blocking, monster backstab query, and fps_shot module pass. 325 suites, 803 cases, 606982 assertions.
- U11: Training target role separation (fps_training_target) with independent health/reset, victory/room-clear isolation, head anchor projection and LOS-aware HUD enemy bar presentation (fps_hud_model), and GPU HUD integration pass. 327 suites, 812 cases, 607064 assertions.
- U12: Weapon-specific recoil and spread profiles (fps_recoil), AK/P90/Glock/Shotgun climbing/oscillation patterns, knife zero-recoil guard, stance/movement multipliers, deterministic pellet spread hashing, slot-switch cooldown preservation, and dynamic crosshair gap pass. 328 suites, 820 cases, 607160 assertions.
- U13: Muzzle flash, bullet tracer, and impact particle feedback (fps_muzzle_effects, tracer_pass), additive effects mesh pipeline, world-depth-tested non-writing rendering, and feedback event consumption pass. 330 suites, 831 cases, 607402 assertions.
- U14: Material-aware persistent impact decals (fps_impact_pool, decal_pass), tangent basis generation, receiver-local storage, generation tracking, deterministic FIFO recycling, depth bias offset, and opaque world->decal->transparent effect->viewmodel->UI pass sequence pass. 332 suites, 841 cases, 607539 assertions.
- U15: Skeletal mesh, skeleton, and clip asset loaders (loader_skeleton, loader_skinned_mesh, loader_skeletal_clip), offline skeletal cooker (cook_fps_skeletal.py), cooked fps_arms and fps_zombie .skel/.smesh/.sclip assets, and manifest registration pass. 335 suites, 850 cases, 607668 assertions.
- U16: CPU pose sampling, lerp/slerp interpolation, parent hierarchy global transforms, inverse-bind palette computation, fixed-step marker collection, crossfading and animation player (skeleton_pose, clip_sampler, clip_events, animation_player) pass. 339 suites, 860 cases, 607796 assertions.
- U17: GPU skinning integration (skinned_mesh_pass, fps_skinned shaders, RHI UBYTE4 vertex format, 2304B push uniforms, skinned_mesh_gpu_upload, CPU reference skinning verification, arms and zombie rendering pass integration) pass. 340 suites, 864 cases, 607872 assertions.
- U18: NPC visuals, animation state machine, and navigation integration (fps_monster_visuals with zombie/crawler/tank body bounds, eye height, and head anchor; fps_monster_animation with idle/chase/attack/hit/death, single-hit attack window, and single-score death guard; fps_monster_navigation with door waypoints, line-of-sight checks, stuck detection, and lateral avoidance) pass. 343 suites, 875 cases, 607962 assertions.
- U19: Knife grip swings and contact-timed melee (fps_melee with swept blade tip/root queries, AttackId bounded hit set deduplication, contact-frame backstab and obstruction verification; fps_viewmodel_anim with windup/active/recovery diagonal slash curves replacing whole-group roll; cancel on pause/death/slot-switch) pass. 345 suites, 886 cases, 608068 assertions.
- U20: Detachable magazine and weapon-specific reload state machine (fps_reload_state with empty mag, tactical reload, shotgun tube step states, magazine absence fire guard; fps_magazine_props with bounded dropped magazine physics pool, gravity, drag, ground bounce and expiration recycling) pass. 347 suites, 896 cases, 608157 assertions.
- U21: Independent interactable scene bindings (fps_scene_bindings, fps_scene_json with FpsInteractableComponent, FpsHingeComponent, FpsGurneyComponent reflection registration, multi-instance prop support per room, C# editor EntityDtoConverter/FpsInteractionComponents split, and scene round-trip sync across rendering, raycast, and collision) pass. 349 suites, 901 cases, 608284 assertions.
- U22: Focused interaction selection and binding-aware localized tooltip pipeline (fps_interaction_focus, fps_interaction_state with ray/reach/cone/LOS/hysteresis/linger evaluation, hand action arbiter, rising-edge interact latching, and EN/TR rebind-aware tooltip formatting across HUD/snapshot) pass. 351 suites, 908 cases, 608450 assertions.
- U23: Hinged object pose and collision synchronization (fps_hinged_object with Parent*Hinge*Angle*InverseHinge*Leaf transforms, continuous leaf emission in fps_surface_query, broadphase world AABB + narrowphase local OBB ray/circle/sweep queries, angular-substepped closing obstruction stop/reopen policies, nav_revision updates on partial opening, and receiver-local decal rotation) pass. 352 suites, 912 cases, 608529 assertions.
- U24: Hand contact IK and door opening interaction pipeline (two_bone_ik solver with pole vector, reach ratio and wrist twist clamp; fps_hand_interaction with REACHING->GRASPING->MOVING_LEAF->RELEASING and LOCKED_JIGGLE sequences, player-side away open direction, handle world socket tracking, occlusion/distance rejection, and focus/death/pause guards) pass. 354 suites, 920 cases, 608653 assertions.
- U25: Interactive hospital refrigerator asset and dual-surface hinge pipeline (cooked hospital_fridge.mesh3d/.tex with hollow interior, shelves and gasket + hospital_fridge_door.mesh3d/.tex; split body/door surface emission in fps_surface_query; U24 hand contact fridge open/close exposing interior body to raycasts; multi-fridge instance independence, closing obstruction stop, and door-leaf decal rotation) pass. 354 suites, 922 cases, 609552 assertions.
- U26: Gurney lying and collision-safe exit interactions (fps_gurney_interaction with model-space entry/lying/exit sockets, yaw/pitch look limits, STANDING->APPROACH->LOWERING->LYING->RISING state machine, viewmodel lowering weight, dual exit socket collision & LOS clearance verification, blocked-exit warning, and damage/death/pause release guards) pass. 355 suites, 927 cases, 609715 assertions.
- U27: Localized font cooking and reusable text layouts (cook_fps_fonts.py, noto_sans_regular.fnt and noto_sans_bold.fnt with 114 codepoints including full Turkish character set and OFL license, loader_font_atlas NaN/UV/codepoint uniqueness validation, ui_text_shaper word-boundary wrapping, long token breaking, UTF-8 safety, caller-owned quad buffer support via ui_text_shaper_shape_into_buffer, and generational ui_font_cache with O(1) ASCII/Turkish fast table) pass. 356 suites, 932 cases, 609757 assertions.
- U28: Native FPS HUD rendering with GPU font and panel batches (fps_ui_renderer, ui_render_pass, ui_widget_tree, ui_batch vert/frag shaders, mesh_pipeline_create_ui, dynamic crosshair/hit-marker/health-armor bars/weapon card/tooltip/enemy bars/victory-gameover banners, batch texture splitting and coalescing, 16k quad safety limits, eliminating 540p CPU bitmap clear/draw/upload in GPU frame loop) pass. 357 suites, 939 cases, 610116 assertions.
- U29: Responsive FPS HUD typography, safe areas, and layout tokens (fps_hud_layout, fps_ui_theme, fps_ui.cfg, 640x360 compact/720p/1080p/1440p profiles, fixed ammo columns for mag/reserve, true noise semantics, knife melee status, and verified non-overlapping cards across all target resolutions) pass. 359 suites, 952 cases, 610317 assertions.
- U30: Enemy health prompts, reload presentation, and FPS menu screens (fps_ui_menu, fps_hud_model, fps_ui_renderer; enemy bar trail_width and vertical overlap stacking; reload progress bar and magazine-absence warning; unavailable/locked tooltip styling; GPU font/layout Pause, Help, Game Over, and Victory menu screens; keyboard and mouse navigation/clicks; persisted preferences to @user://ui_preferences.cfg) pass.
- U31: FPS feedback transitions, drop shadows, and accessibility (fps_ui_feedback, fps_ui_renderer; smooth tooltip fade in/out, hit/kill marker transitions, damage vignette flash, weapon slot switch fade, drop shadow text contrast, low ammo warning helper, reduced motion support, independent UI clock) pass.
- U32: Combined gameplay cancellation and resource safety integration (test_fps_combined_safety; reload/knife cancellation on pause/death/slot-switch, hand door contact & gurney exit clearance verification, multi-consumer event stream drain, ring wrap invariants, single-score death guards, session restart teardown and zero memory leak verification) pass.
- U33: Native visual and audible acceptance evidence (validate_fps_visuals.ps1; 24 offscreen GPU snapshot BMPs across 8 scenario variants and 3 resolutions [640x360, 720p, 1080p] with verified unique SHA256 hashes; docs/validation/fps_acceptance_evidence.md and build/fps_visual_validation.json) pass.
- U34: Full-route combat and interaction frame budgets validated (docs/validation/fps_polish_u34_perf.json; 1920x1080 release benchmark achieving 143.99 average FPS, p99 7.67-7.90 ms, worst 12.53 ms, and zero frames exceeding 50 ms) pass.
- U35: Final delivery, editor integration, and standalone packaging (build/fps-playable/HospitalFPS.exe; 12/12 C# editor self-tests, --self-test-native-fps, --self-test-blender, and --self-test-package verified; complete self-contained standalone playable bundle packaged; entire FPS polish plan U00–U35 completed) pass.
- Planned features and decisions remain in docs/plan/11*. Runtime changes will be recorded only after their tests pass.
- User-owned data/scenes/editor_autosave.scene must be preserved and excluded from task commits.
## FPS Native Runtime Delivery — 2026-11-03
- Implementation ledger and remaining acceptance work: [docs/plan/10_fps_runtime_delivery.md](docs/plan/10_fps_runtime_delivery.md). This milestone does not complete the full horror-game content plan.
- FPS Game mode and standalone now use the same C17 module and SDL_GPU mesh renderer; the editor embeds a separately owned native process.
- Real framebuffer presentation, indexed GPU meshes, shader uniforms, HUD composition, VSync, frustum culling, render-only pose interpolation, focus/pause handling, validated CLI options and real frame CSV telemetry are connected.
- New modules: engine_app_scene, engine_bootstrap_mounts, engine_run_options, frame_telemetry, rhi_uniforms, mesh_gpu, mesh_pipeline, sdl_gpu_framebuffer, sdl_gpu_upload_ops.
- New game modules: fps_combat, fps_monster_world, fps_hospital_geometry, fps_hospital_props, fps_level_settings, fps_render_settings, fps_gpu_view/assets/draw/mesh_assets, fps_game_events, fps_game_interpolation, fps_view_buffers.
- Level and viewmodel parameters: data/configs/fps_level.cfg and fps_renderer.cfg. Models resolve through data/manifests/fps_assets.manifest and AssetRegistry; @manifests:// is now mounted.
- OBJ loading no longer silently truncates large meshes; negative indices, polygon triangulation, exponent coordinates and corrupt index rejection are tested. Binary mesh loading validates alignment, sizes, indices and submeshes.
- Shared eight-room geometry, eight real doors, final-door unlocking, aim-based combat occlusion and furniture collision replace inconsistent rendering/collision paths.
- Desktop weapons and five grip poses are baked through prepare_fps_weapons.py and prepare_fps_arms.py with Blender 2.79 for legacy rigs. Hospital gurney/vending meshes use prepare_hospital_assets.py; originals are unchanged.
- Offscreen GPU validation: fps_gpu_frame/snapshot, rhi_readback, sdl_gpu_readback, mock_rhi_texture_io and frame_snapshot provide hidden-window rendering, synchronized readback and VFS BMP export. CLI: --snapshot @user://image.bmp --variant 1 --width 1280 --height 720.
- validate_fps_visuals.ps1 passed 15 GPU images across five weapons and three resolutions; it verifies file integrity and variant separation. Benchmark windows do not take keyboard focus; snapshot audio is muted.
- Source hashes, import profiles and attribution notices live in data/manifests and data/licenses. Hospital source notice restricts commercial use; runtime skeletal animations and PBR are still outstanding.
- Test gates: Debug CTest and Windows UBSan-trap preset pass; this MinGW sanitizer configuration does not establish AddressSanitizer coverage.
- Editor integration checks cover native FPS attach/resize/restart/scene isolation, valid Blender export and stale-output rejection, and launching a self-contained Windows package.
- Current 514c585 build at 1080p, three 60-second spawn-rotation runs: 143.15/143.52/143.47 average FPS; p99 8.27/7.83/8.06 ms; worst 25.59 ms; zero frames over 50 ms. Evidence: docs/validation/fps_gpu_1080p_514c585_2026-11-03.json. This does not validate the complete level route or guarantee every frame fits 16.67 ms.
- Playable package output: build/fps-playable/HospitalFPS.exe. User telemetry and editor recovery scenes are excluded from packaging.
- FPS localization: fps_hud_texts caches 25 EN/TR catalog values by locale generation; dungeon_font_unicode supplies Turkish bitmap glyphs. F10 swaps locale even while paused; --locale selects startup language.
- HUD uses a validated fps.hud.reference_height logical texture (960x540 at 1080p); CPU fill/upload bytes drop 75%. Full-resolution snapshots use a separate checked readback allocation. Stance text no longer overlaps its same-color indicator.
- Monster spawn uses room-bounded grids, preflights total capacity, and checks collision for each spawn; invalid movement/collision inputs propagate typed errors.
- Final verification: Debug, Release and MinGW UBSan CTest pass; 25 native GPU images cover all five weapons, EN/TR, 640x360 through 1920x1080 and odd 641x361 stride.
- ray3_intersect_aabb_contact centralizes 3D slab clipping with entry/exit, face normals and boundary policy; standard ray queries no longer stop at one million units. Long-range, tiny-direction, invalid input and inside-origin tests pass.
- fps_hospital_motion sweeps expanded shared wall/door/furniture bounds, resolves earliest contact and slides on blocked axes for both players and monsters. No heap allocations; this preserves the horizontal conservative footprint and does not implement full 3D capsule/step/slope support.
- Pre-existing data/scenes/editor_autosave.scene changes are user-owned and must be preserved.
## 1. Executive Identity and Architecture
- **Engine Standard**: Pure ISO C17 (`-std=c17`), zero compiler warnings under `-Werror` / `/WX`, zero global mutable state, zero magic literals.
- **Platform & Media**: SDL3 (`SDL_GPU`, `SDL_Events`, `SDL_AudioStream`, `SDL_Window`), strictly encapsulated behind domain abstraction interfaces.
- **Build Executor**: Ninja exclusively, configured via CMake Ninja presets (`CMakePresets.json`).
- **Dimensional Strategy**: 2D-First launch with 100% dimension-agnostic core (`Vec3`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `RhiDevice`, `Transform3D`).
- **Subsystem Milestone**: Phases 1 through 18 complete. Full Game Engine Editor, Scripting, Project & Scene Management operational:
  - Detailed editor and legacy milestone history: [docs/architecture/10_editor_memory_history.md](docs/architecture/10_editor_memory_history.md).
- **Test Metrics**: 363 suites, 984 cases, 611,054 assertions passing (0 failures, 0 leaked bytes, 0 compiler warnings) + 12/12 headless C# Editor self-test suites.
---
## 2. Toolchain, Presets, and Operational Commands
- **Toolchain**: MinGW-w64 GCC 15.2.0 (`x86_64-w64-mingw32`, POSIX threads, UCRT) at WinLibs path.
- **Build Tools**: Ninja 1.13.2, CMake 3.26+ at `C:\Program Files\CMake\bin`.
- **SDL3 Distribution**: MinGW binary distribution fetched via CMake `_deps/sdl3_mingw_prebuilt-src`.
- **Defined Presets** (`CMakePresets.json`):
  - `ninja-debug`: Debug symbols (`-g`), assertions active, sanitizers off.
  - `ninja-asan-ubsan`: AddressSanitizer and UndefinedBehaviorSanitizer enabled.
  - `ninja-headless-ci`: Automated test suite in headless mode.
  - `ninja-release`: Release optimizations (`-O3`), IPO/LTO active.
- **Operational Commands**:
  - Build: `ninja -C build/ninja-debug`
  - Run All Tests: `ctest --test-dir build/ninja-debug --output-on-failure`
  - Direct Test Binary: `.\build\ninja-debug\engine_test_runner.exe`
  - Suite Filter: `.\build\ninja-debug\engine_test_runner.exe --suite=<name>`
  - Compliance Gate: `powershell -NoProfile -ExecutionPolicy Bypass -File .agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1`
---
## 3. Subsystem Domain Topology (24 Domains)
| Domain | C/H | Primary Structs | Architectural Responsibility |
| :--- | :--- | :--- | :--- |
| `src/core` | 8/17 | `EngineApp`, `ClockSource`, `TimeAccumulator`, `StringView`, `EngineAppPacer`, `GameModule` | App bootstrap, lifecycle, fixed time loop (60Hz), monotonic clocks, DLL game module registry |
| `src/memory` | 8/9 | `Allocator`, `OsMemoryBackend`, `TrackingAllocator`, `LinearArena`, `FrameArena`, `PoolAllocator`, `FreelistAllocator` | Zero direct OS heap calls, per-frame O(1) reset, OOM test sweeps |
| `src/containers` | 6/12 | `Handle`, `DenseArray`, `SlotMap`, `HashTable`, `StringIntern`, `RingBuffer` | Generational indexing (32b index / 24b gen / 8b type), Robin Hood hashing |
| `src/math` | 12/13 | `Vec2/3/4`, `Quat`, `Mat4`, `AABB3`, `Ray3`, `Frustum`, `Transform3D`, `Transform2D` | Unified SIMD/scalar math, TRS matrices, raycasts, bounding volumes |
| `src/log` | 3/4 | `LogContext`, `LogSinkMemory`, `LogSinkVfs` | Severity routing, buffered thread-safe sinks, zero heap per log |
| `src/vfs` | 7/8 | `VfsContext`, `VfsPath`, `VfsBackendOs`, `VfsBackendMock`, `VfsBackendArchive` | Virtual mount dispatch (`@config`, `@locales`, `@assets`, `@scenes`, `@user`) |
| `src/config` | 6/8 | `ConfigStore`, `ConfigLexer`, `ConfigParser`, `ConfigSchema`, `ConfigWatcher` | Typed configuration store (bool, int64, float64, str, tuple, arr), hot reload |
| `src/i18n` | 6/7 | `I18nContext`, `I18nCatalog`, `I18nManifest`, `I18nFormatter`, `I18nUtf8` | UTF-8 validator, locale lookup (`en-US`, `tr-TR`), plural categories |
| `src/platform` | 5/7 | `PlatformWindow`, `PlatformBackendVTable`, `Sdl3PlatformBackend`, `MockPlatformBackend` | Abstract windowing, DPI, event pump, headless mocks |
| `src/input` | 4/5 | `InputManager`, `InputActionMap`, `InputDeviceState`, `InputBindingLoader` | Action chord mapping, analog deadzones, multi-device input state |
| `src/audio` | 6/7 | `AudioEngine`, `AudioMixer`, `AudioSpatial3D`, `Sdl3AudioBackend`, `MockAudioBackend` | 3D spatial attenuation (rolloff models), bus mixing, stream output |
| `src/renderer` | 37/48 | `RhiDevice`, `RenderGraph`, `RenderQueue`, `CameraSystem`, `MaterialCache`, `Sw3dTarget`, `Sw3dRaster`, passes | RHI isolation, SDL_GPU pipelines, 2D sprite/tilemap, 3D shadow/PBR, sw3d near-plane clipping rasterizer |
| `src/ui` | 4/5 | `UiWidgetTree`, `UiLayout`, `UiTextShaper`, `UiRenderPass` | Flex/anchor layout, font glyph shaping, Turkish Unicode, batch draw |
| `src/physics` | 13/16 | `World2D`, `World3D`, `PhysicsEcsBridge`, `Collider2D/3D`, `BroadphaseGrid2D/BVH3D` | 2D/3D dual simulation, collision matrix, raycasts, impulse solvers |
| `src/ecs` | 7/8 | `EcsWorld`, `EcsSparseSet`, `EcsEntityPool`, `EcsQuery`, `EcsScheduler`, `TransformSystem` | Cache-friendly archetype/sparse-set ECS, deferred command buffers |
| `src/scene` | 6/7 | `SceneManager`, `SceneHierarchy`, `SceneSerializer`, `PropertyReflection`, `SceneCommands`, `SceneTemplate` | Node trees, parent-child transforms, command pattern manipulation, templates |
| `src/assets` | 16/24 | `AssetRegistry`, `AssetManifest`, `AssetLoaderTable`, `AssetHotReloadWatcher`, 10 loaders | Async/sync loading, dependency resolution, ref counting, hot reload |
| `src/debug` | 4/5 | `TelemetryTracker`, `ProfilerOverlay`, `ReplayRecorder`, `ReplayPlayer` | Ring-buffer frame telemetry, HUD debug graph, bit-exact deterministic replay |
| `src/game` | 45/53 | `DungeonGame`, `DungeonView`, `FpsGame`, `FpsView`, `GameModuleRegistry`, `DungeonGameModule`, `FpsGameModule`, items | Procedural dungeon, 3D FPS horror hospital outbreak, sw3d integration, decoupled GameModule VTable registry |
| `src/editor` | 34/35 | `EditorContext`, `EditorHistory`, `EditorDockspace`, `EditorCamera`, `EditorGizmo`, `EditorPicker`, `EditorGrid`, `EditorPanelHierarchy`, `EditorPanelInspector`, `EditorPanelAssets`, `EditorPanelConsole`, `EditorFont`, `EditorPanelsDraw`, `EditorView`, `EditorOverlay`, `EditorApp`, `EditorMain`, `EditorItemPalette`, `EditorMenuBar`, `EditorProjectDialog`, `EditorTheme`, `EditorLayoutPresets`, `EditorAssetBrowser`, `EditorContextMenu`, `EditorAttributeEditor`, `EditorComponentModal`, `EditorPhysicsDebug`, `EditorTilePainter`, `EditorCameraPreview`, `EditorSimController`, `EditorProfilerHud`, `EditorDragDrop`, `EditorCameraController`, `EditorBuild` | 2D/3D viewport camera, transform gizmo picking, screen raycasting, adaptive grid, dockspace layout engine, hierarchy, inspector, asset browser, console, font, panel drawer, standalone editor app, in-game overlay, item palette presets, interactive 8-dropdown menu bar, project dialogs, unity dark slate theme, layout presets, project asset explorer, context templates, script attribute editor, add-component modal, physics wireframe visualizer, tilemap painter, camera PIP preview, simulation frame stepper, telemetry profiler HUD, drag-and-drop scene editing, viewport camera controller, in-editor executable builder |
| `src/blueprint` | 4/5 | `BlueprintNode`, `BlueprintGraph`, `BlueprintCompiler`, `BlueprintVm` | Visual scripting node graph DAG, pin type checking, bytecode compilation, deterministic VM execution |
| `src/script` | 2/3 | `ScriptContext`, `ScriptBinding`, `ScriptDescriptor` | Embedded scripting runtime, memory tracking via custom Allocator, native reflection bridges |
| `src/gameplay` | 2/3 | `CharacterControllerState`, `InventoryContainer`, `InventoryItem`, `InventorySlot` | 2D/3D sprint controller, stamina dynamics, jump impulse, stackable slot inventory, weight limits |
| `src/project` | 2/3 | `ProjectManifest`, `ProjectManager` | Project manifest serialization/deserialization, multi-project workspace lifecycle |
---
## 4. Canonical Core APIs and Types
- `EngineResult`: `ENGINE_RESULT_OK` (0), `ENGINE_RESULT_ERR_INVALID_ARGUMENT`, `ENGINE_RESULT_ERR_OUT_OF_MEMORY`, `ENGINE_RESULT_ERR_NOT_FOUND`, `ENGINE_RESULT_ERR_CAPACITY_EXCEEDED`, `ENGINE_RESULT_ERR_IO_FAILURE`.
- `Allocator`: Injected pointer; functions `allocator_alloc`, `allocator_alloc_zeroed`, `allocator_realloc`, `allocator_free`.
- `StringView`: Non-owning view `{ const char *bytes; size_t length_bytes; }`; `string_view_from_cstr`, `string_view_from_parts`, `string_view_equals`, `string_view_slice`.
- `Handle`: 64-bit packed identifier (32-bit slot index, 24-bit generation, 8-bit resource type tag); `handle_is_valid`, `handle_pack_u64`, `handle_unpack_u64`.
- `Transform3D`: Unified spatial transform `{ Vec3 position; Quat rotation; Vec3 scale; }`; converts to `Mat4` via `mat4_trs(pos, rot, scale)`.
- `ComponentDescriptor`: `{ const char *name; size_t size; size_t alignment; }`; registered via `ecs_world_register_component`.
---
## 5. Runtime Execution and Frame Pipeline
- **Monotonic Clocks & Pacing**: `clock_source_now_ticks` computes high-resolution nanosecond delta time. `EngineAppPacer` enforces absolute drift-free frame targets, VSync sleep bypass, and reference resets.
- **Frame Arena Reset**: `frame_arena_begin_frame` resets transient scratch allocator in O(1) time.
- **Event Dispatch**: `platform_window_poll_events` drains window events into `InputManager` with input edge latching.
- **Fixed Timestep Accumulator**: `time_accumulator_consume` steps fixed physics ticks with substep budget and drop telemetry.
- **Physics ECS Bridge**: `physics_ecs_bridge_step_2d` and `step_3d` resolve collisions and update `Transform3D`.
- **Transform Propagation**: `ecs_transform_system_update` normalizes quaternions and cascades world matrices.
- **Camera Updates**: `camera_controller_2d_update` / `3d` updates view and projection matrices.
- **Spatial Audio**: `audio_engine_update` computes listener orientation and emitter attenuation.
- **Render Extraction**: `render_extract_system` extracts active sprites and meshes into `RenderQueue`.
- **Render Graph Submission**: Passes execute in DAG topological order, recording and submitting to `RhiDevice`.
---
## 6. Memory Model and Allocator Contracts
- `OsMemoryBackend`: Exclusive point of OS heap calls; manages aligned system allocations.
- `TrackingAllocator`: Monitors active bytes, peak watermark, allocation count; catches leaks and double frees.
- `FailingAllocator`: Injects synthetic OOM on exact N-th call for 100% deterministic failure testing.
- `LinearArena`: Scratch memory with fast pointer bump and checkpoint rollback.
- `FrameArena`: 2MB per-frame scratch memory reset at frame start; zero allocations in hot loop.
- `PoolAllocator`: Fixed-stride O(1) chunk allocation with 64-byte SIMD alignment.
- `FreelistAllocator`: Variable-size allocations with boundary-tag block coalescing.
---
## 7. VFS Mounts, Configs, and Localization Mapping
- **Mount Table**:
  - `config` -> `data/configs/` (`engine.cfg`, `audio.cfg`, `physics.cfg`, `renderer.cfg`, `input_bindings.cfg`, `memory.cfg`, `user.cfg`)
  - `locales` -> `data/locales/` (`locale_manifest.cfg`, `en-US.loc`, `tr-TR.loc`)
  - `assets` -> `data/assets/` (textures, sounds, models, atlases, tilemaps, fonts)
  - `scenes` -> `data/scenes/` (`vertical_slice_2d.scene`, `vertical_slice_3d.scene`)
  - `user` -> `data/user/` (save states, user overrides)
- **URI Format**: Logical URI `@scheme://relative/path` validated by `vfs_path_parse_uri`.
- **Mount API Invariant**: Plain scheme string passed to `vfs_context_mount` (`"config"` not `"@config"`).
- **Config Store**: Hierarchical dot-separated keys (`engine.window.width`), typed values (`int64`, `float64`, `bool`, `string`, `tuple`, `array`).
- **I18N**: Keyed by `LOCALE_KEY_*` constants, UTF-8 validated, plural category evaluation (`one`, `other`).
---
## 8. ECS Components, RHI Passes, and Physics Pipeline
- **Component Registry**:
  - `Transform3D`: Position (`Vec3`), Rotation (`Quat`), Scale (`Vec3`).
  - `Sprite2DComponent`: Texture handle, UV min/max (`Vec2`), size (`Vec2`), color (`Vec4`), layer, z-order.
  - `StaticMesh3DComponent`: Mesh asset ID (`uint32_t`), material ID (`uint32_t`), shadow casting flag.
  - `CameraComponent`: Orthographic/Perspective, FOV/ortho size, near, far, aspect ratio.
  - `Light3DComponent`: Directional/Point/Spot, color (`Vec3`), intensity, attenuation range.
  - `RigidBody2D` / `Collider2D`: Dynamic/Static/Kinematic, mass, friction, restitution, Circle/Box/Capsule shapes.
  - `RigidBody3D` / `Collider3D`: 3D linear/angular velocity, inertia tensor, Sphere/Box/Capsule colliders.
- **Render Passes & Shaders**:
  - 2D: `SpriteBatchPass` (instanced quads, texture sort), `TilemapPass` (chunked culling), `Debug2DPass`.
  - 3D: `ShadowDepthPass` (depth map), `ForwardLitPass` (PBR ambient/dir/point), `SkyboxPass`, `Debug3DPass`.
  - Software 3D (`sw3d`): Sutherland-Hodgman near-plane clipping (`sw3d_clip`), perspective-correct inverse-Z barycentric rasterizer (`sw3d_raster`), outward backface culling, `sw3d_target` blit.
  - Decoupled Game Registry (`game_registry`): Dynamic `GameModuleRegistry`, `GameModuleVTable`, clean engine core separation.
  - Shaders (`data/shaders/`): `sprite_batch`, `shadow_depth`, `mesh_forward_pbr`, `skybox`.
- **Physics Simulation**:
  - 2D: Uniform spatial hash broadphase, SAT/Circle narrowphase, sequential impulse solver.
  - 3D: Dynamic BVH broadphase, GJK/EPA/primitive narrowphase, constraint solver.
---
## 9. Audio, UI, and Asset Architecture
- **Audio Specs**: 48,000 Hz, 32-bit float stereo; 3D inverse-distance attenuation rolloff, multi-bus mixer.
- **UI System**: Anchor-based layout with min/max bounds; UTF-8 text shaper with Turkish glyph coverage; batch quad render.
- **Asset Pipeline**: 10 binary format loaders (`texture`, `atlas`, `shader`, `wav`, `tilemap`, `mesh_3d`, `font`, `material`, `scene`, `package`); software 3D mesh rasterization (`fps_view_mesh`) with automatic horizontal centering, ground alignment, and unit-height normalization; Web asset packaging (`WebAssetPacker`) with Base64 audio URIs and compact JSON mesh geometry; default root `projects/` directory creation.
- **Scene Graph**: Transform hierarchies, component serialization, slot-map entity persistence.
- **Telemetry & Debug**: Ring-buffer frame timings, profiler HUD overlay, bit-exact replay stream serialization.
---
## 10. Test Framework and Verification Fixtures
- **Test Architecture**: 310 suites, 777 cases, 593,377 assertions with zero leaks across all nominal and failure paths, plus 12 headless C# Editor self-test suites (`GameEngine.Editor.exe --self-test`).
- **Engine Pacing & Stability Overhaul**: SW3D rasterizer CW/CCW winding fix & 3D mesh aspect normalization, hospital perimeter AABB collision, HUD typography via `dungeon_font`, WebGL runtime decoupled 60Hz fixed simulation loop from `requestAnimationFrame` with position interpolation (`alpha`), tab visibility accumulator reset, and 16-channel recycling Web audio pool; RHI frame lifecycle (`begin_frame`, `get_frame_info`, `end_frame`), retirement fence queue, and upload ring buffer; linear layer span extraction and 16k batch splitting in `SpriteBatchPass`; dense sparse-set physics bridge; `RenderInterpolation` module with pose history and quaternion slerp; unlocked `CompositionTarget.Rendering` in WPF editor with unmanaged buffer bounds checks and framerate-independent exponential decay camera tracking; verified 0 OS heap allocations in steady frame loop and zero warnings across Debug and Release LTO.
- **Core Fixtures**:
  - `fixture_memory_run_oom_sweep`: Injects incremental synthetic OOM and verifies 100% cleanup with zero active bytes.
  - `fixture_clock_create_mock`: Monotonic mock time source with microsecond stepping.
  - `fixture_vfs_create_mock`: In-memory isolated virtual filesystem with mock mount tables.
  - `fixture_rhi_create_mock`: Headless mock GPU device recording calls without hardware dependency.
---
## 11. Constitutional Invariants and Maintenance Protocol
- **Zero Comments**: Absolute prohibition of `//`, `/*`, `*/`, `#` comments in scripts, or HTML comments in Markdown.
- **300-Line Ceiling**: Every `.c`, `.h`, `.md`, `.cmake`, or `.ps1` file must be `<= 300` physical lines.
- **1:1 Pairing**: Every `.c` file has an identically named `.h` file in the same directory (except `src/main.c`).
- **1:1 Test Mirror**: Every `src/<domain>/<module>.c` must have `tests/<domain>/test_<module>.c` and `.h`.
- **Zero Magic Literals**: All numbers, strings, and masks live in `*_defs.h` via `#define` or `enum`.
- **Allocator Injection**: Zero direct OS heap calls (`malloc`/`free`) outside `os_memory_backend.c`.
- **SDL3 Isolation**: `<SDL3/...>` only allowed in `backend_sdl3` and `backend_sdl_gpu` folders.
- **Dimension Agnosticism**: Core interfaces remain 3D-ready (`Vec3`, `Quat`, `Mat4`, `Ray3`, `RhiDevice`).
- **Maintenance Protocol**: Read `PROJECT_MEMORY.md` at turn kickoff; update metrics, tables, and invariants before committing; never bypass compliance or leave dirty Git tree.
