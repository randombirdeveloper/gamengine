# Horror Atmosphere, Tactical Gear, and Building (Phase G)

## 1. Overview and Scope

Phase G extends the HospitalFPS vertical slice with ten workstreams requested after the Phase F release:

| ID | Workstream | Status |
| :--- | :--- | :--- |
| G1 | Exit entry on the pause menu (landing menu already had one) | Completed |
| G2 | Audio comfort pass (harsh zombie and foley sounds replaced) | Completed |
| G3 | Room light switches wired end to end | Planned |
| G4 | Binocular thermal vision with real heat sources | Planned |
| G5 | Entrance door replacement | Planned |
| G6 | Blood graffiti wall decals | Planned |
| G7 | Behind-the-player jump scare director | Planned |
| G8 | Market: hand grenade, flash grenade, smoke grenade | Planned |
| G9 | Grenade overhaul: stronger blast, self-damage, wall bounce | Planned |
| G10 | Cube throw to breakable build walls | Planned |

## 2. Verified Baseline Audit

Findings from the code audit that drive this plan:

- `fps_room_light` (manager, switch positions, ambient fade) exists with unit tests but has zero callers in the game loop, renderer, input map, or HUD. No switch is placed in any room, so players never see one. Only `room_lights_mask` exists in the save format.
- `fps_binoculars` input, zoom, polarity, and the lens/reticle overlay are wired through `fps_ui_hud_pass`. The thermal look is a colour tint over the whole frame; `fps_thermal_pass_draw_heat_target` has no caller, so monsters do not glow and warm sources are not separated from cold ones.
- Throwables already reflect off surfaces through `collide` using `bounce` from `fps_interactions.cfg`; grenades already damage the player through `apply_grenade` with distance falloff and line-of-sight occlusion. The remaining work is tuning, wall-impact feedback, and tests that lock the behaviour.
- Throwable kinds are `GRENADE`, `FLASH`, `ROCK`, `WEAPON`; there is no smoke kind. The market catalogue (`fps_shop`) holds weapons, ammunition, armor, and medkit only.
- The thrown "cube" is the rock throwable (`FPS_THROWABLE_KIND_ROCK`, drawn with `FPS_GPU_CUBE_SLOT`); no building system exists.
- Doors are generated hospital geometry in `fps_hospital`; no external door model is loaded.
- Harsh audio sources were `sfx_creature_growl.wav` (2.1 kHz formant plus per-sample f0 jitter and white-noise rasp, 9.5 kHz zero-crossing rate), clipped gun and foley files peaking at 1.0, and bright foley (steps, crouch, equip, scope) above 7 kHz zero-crossing rate.

## 3. Dependency Graph

```mermaid
flowchart TD
    G1["G1 Pause exit"] --> GV["Gate: verification and release"]
    G2["G2 Audio comfort"] --> G7
    G3["G3 Room lights"] --> G4
    G3 --> G7
    G4["G4 Thermal heat sources"] --> GV
    G5["G5 Doors"] --> G6
    G5 --> G7
    G6["G6 Graffiti decals"] --> G7
    G7["G7 Jump scares"] --> GV
    G8["G8 Market throwables"] --> G9
    G9["G9 Grenade overhaul"] --> GV
    G10["G10 Build walls"] --> GV
    G8 --> G10
```

## 4. G1 Exit on the Menus (Completed)

- Landing menu already exposes `FPS_MENU_ACTION_EXIT_GAME`; the pause menu now exposes it as its sixth entry using the same `FPS_HUD_LANDING_EXIT` locale key.
- `fps_input_menu` closes the window; the main loop honors the request.
- Layout: six rows end at 93.7 percent of canvas height, above the 94 percent footer.
- Tests: pause item count, last-row action, and keyboard wrap updated in `test_fps_ui_menu`.

## 5. G2 Audio Comfort Pass (Completed)

- `scripts/cook_fps_horror_audio.py` rebuilds growl, attack, and hit: continuous-phase 74 Hz fundamental with slow vibrato, 17 Hz roughness, only low formants (280 and 540 Hz), band-limited breath, three-pole 1.5 kHz low-pass, peak 0.78 to 0.82. Result: 109 Hz zero-crossing rate and no clipping.
- `scripts/soften_fps_audio.py` is an idempotent pass: any clip above 5.5 kHz zero-crossing rate gets a 4.2 kHz low-pass, soft saturation, 4 ms edge fades, and a peak cap that never exceeds the source peak.
- Acceptance: no asset peaks above 0.92 after the pass; ambience and explosion untouched; provenance record updated in `data/licenses/audio_music_license.txt`.
- Follow-up tuning knob: per-event volume in `fps_audio.c` stays the single authority.

## 6. G3 Room Light Switches

Goal: every room has a visible, usable wall switch; turning the light off darkens the room and has gameplay consequences.

1. State: add `FpsRoomLightManager` to `FpsGame`; initialize in `fps_game_lifecycle` with the hospital layout; persist through `room_lights_mask` in the save slot schema (already reserved).
2. Placement: put each switch on the wall beside the room entry at 1.4 m height, normal facing the room interior, derived from door anchors (see G5) instead of the current room-corner guess, so it is never inside a wall.
3. Interaction: register a switch as an `FpsInteractionTarget` with prompt key `LOCALE_KEY_FPS_PROMPT_LIGHT_SWITCH`; the existing focus raycast shows the tooltip within reach; the rebindable `FPS_INPUT_INTERACT` action toggles.
4. Rendering: a small switch plate mesh with an emissive indicator (green lit, red dark) drawn in `fps_gpu_draw_props`; per-room ambient from `fps_room_light_get_ambient` multiplies the forward-lit pass ambient and light intensities for geometry inside the room bounds.
5. Gameplay: dark rooms halve monster sight range via `fps_ai_perception`; noise from the click is posted to `fps_noise_field`; binoculars (G4) and the flashlight remain usable in the dark.
6. Audio: soft click foley, new `FPS_AUDIO_EVENT_SWITCH`.
7. Config: reach, ambient levels, and indicator colours move to `fps_interactions.cfg`.
8. Tests: toggle through interaction, save and load roundtrip, ambient fade, perception range reduction, OOM and leak sweep.

## 7. G4 Binocular Thermal Vision

Goal: the binocular view reveals heat sources through walls-free line of sight and tints cold geometry, as a real thermal imager does.

1. Heat model: `fps_heat_source` descriptors (monster, player echo, grenade after explosion, lit switch lamp) with temperature, falloff radius, and decay rate in `fps_thermal.cfg`.
2. Scene pass: add a full-frame thermal resolve pass in the render graph that converts scene luminance to a white-hot or black-hot palette and composes heat sprites; no SDL3 types leak outside `backend_sdl_gpu`.
3. Heat targets: project each active monster's chest and head anchors into screen space (`fps_gpu_camera` matrices) and call `fps_thermal_pass_draw_heat_target` with intensity from temperature; dead monsters cool over 20 s.
4. Optics: keep raise animation, lens mask, 1x/2x/4x/8x zoom, polarity toggle, battery drain, and HUD telemetry; add range readout from the center raycast.
5. Darkness synergy: in unlit rooms the thermal view keeps full brightness, giving binoculars a clear tactical role next to G3.
6. Controls: confirm Q equip, N polarity, X zoom are listed in the controls tab and the tutorial.
7. Tests: heat projection bounds, behind-camera culling, polarity palette, capacity rollback, zero allocation per frame.

## 8. G5 Entrance Door Replacement

Source: Desktop `52-entrance_door` (25,651 polygons, four parts, V-Ray materials, three JPG textures including a 6.8 MB mahogany map).

1. Import pipeline: new `scripts/prepare_fps_doors.py` reads `export/Entrance_Door__vray.obj`, splits the four parts (frame, leaf, handle, glass or trim), scales millimetres to metres (174.81 x 32.92 x 212.87 mm becomes 1.75 x 0.33 x 2.13 m), recentres the hinge on the origin, decimates the leaf to a render budget of 6,000 triangles, and cooks `fps_door.mesh3d` through `cook_fps_meshes.py`.
2. Textures: downscale mahogany to 1024 px and the two brass maps to 512 px, convert to the cooked texture format, and register in `fps_assets.manifest` with SHA-256 and license notes.
3. Doorway fit: scale the model non-uniformly to each doorway width and height from `fps_hospital` door anchors; the door sits in the existing wall opening with a frame trim hiding the seam.
4. Behavior: closed, opening, open, closing state machine in `fps_door.c` with hinge swing up to 100 degrees, collision toggled by state, blocked-by-monster rule, and locked-until-objective doors reading `FpsObjectiveManager`.
5. Interaction: focus prompt, rebindable interact, creak foley that is low-pass filtered per G2 rules.
6. Rendering: static mesh instances batched by material; leaf animated through a hinge transform only.
7. Save: door open mask stored beside `room_lights_mask`.
8. Tests: import validation (bounds, triangle budget, no NaN), state machine edges, collision toggle, capacity, OOM and leak sweep.
9. Acceptance: every room door in the seven sections uses the new model; old procedural door boxes removed; frame time delta under 0.3 ms.

## 9. G6 Blood Graffiti on Room Walls

1. Texture sourcing: only CC0 or self-authored art is allowed. Preferred path is procedural generation by `scripts/cook_fps_graffiti.py` (brush-stroke glyphs, runs, drips, handprints, smears, tally marks) producing 2048 px RGBA atlases with transparent backgrounds. Any downloaded CC0 grunge or splatter texture is recorded in `data/licenses/graffiti_license.txt` with source URL and date.
2. Message set: short phrases baked into atlas cells, in English and Turkish variants selected by locale through the manifest, never as strings in C (for example "BEHIND YOU", "ARKANDA", "RUN", "KACMA", tally marks, handprints).
3. Decal system: reuse the existing decal pipeline (decal vertex and fragment shaders) with a `FpsWallDecal` table: atlas cell, world anchor, wall normal, size, rotation, tint, drip length, and room index.
4. Placement: deterministic per-room seeded placement on wall faces at least 1.2 m wide and clear of doors, switches, and props; two to five decals per room, more near jump scare triggers (G7).
5. Look: wet-blood shader term with specular streak and animated slow drip on the lower edge; darkness (G3) keeps them readable with a subtle emissive-free dark red albedo.
6. Budget: at most 64 decals visible, instanced draw, zero per-frame allocation.
7. Tests: placement never overlaps openings, seed determinism, locale cell selection, capacity rollback.

## 10. G7 Jump Scare Director

1. Director: `fps_scare_director` state machine (Idle, Armed, Cooldown) with a scare budget per section, minimum 90 s between scares, and no scare while in combat, reloading, in the shop, or below 25 percent health.
2. Scare kinds: behind-the-player lunge (creature spawns 3 to 4 m behind after the player passes a trigger volume and sprints in), door slam, light cut through G3 manager, wall-crawler peek at a vent, and a corridor apparition that vanishes when looked at.
3. Behind-player lunge: pick a navigation point behind the view cone with LOS, spawn a scripted scare actor with a short dash, then hand off to normal AI or despawn; bite damage is capped for fairness.
4. Cues: soft heartbeat riser (G2 filter rules), camera flinch, brief vignette pulse, and a stinger that stays below the loudness cap; no flashing above photosensitivity limits.
5. Accessibility: settings toggle "Reduced scares" and "Photosensitivity safe" stored in the settings store with localized labels.
6. Determinism: seeded RNG stored in save and replay streams.
7. Tests: eligibility rules, spawn geometry behind the player, cooldown, save and replay determinism, leak sweep.

## 11. G8 Market: Grenade, Flash, Smoke

1. Catalogue: add `FPS_SHOP_CAT_THROWABLE` and entries Hand Grenade, Flash Grenade, Smoke Grenade with prices, stack amounts, and per-kind carry caps in `fps_shop_defs.h` and config.
2. Purchase: `fps_shop_purchase` adds to `FpsThrowableWorld.inventory`; can-purchase fails at cap.
3. Smoke kind: new `FPS_THROWABLE_KIND_SMOKE`; on detonation spawns a `FpsSmokeCloud` (radius, duration, density curve) that blocks monster LOS in `fps_ai_perception`, attenuates the player view with fog billboards, and is dispelled slowly.
4. Art: shop cards cooked by `cook_fps_shop_art.py`; reuse Desktop `10-mk13-flash-bang-grenade` and `Grenade model` for icons and world meshes; add controls for the smoke key (rebindable).
5. HUD: grenade count widgets per kind.
6. Locale: item names and descriptions via `LOCALE_KEY_FPS_SHOP_*`.
7. Tests: purchase, cap, price deduction, smoke LOS block, shop layout with 14 items on wide and portrait canvases, OOM sweep.

## 12. G9 Grenade Overhaul

1. Blast: raise `grenade_radius` and `grenade_damage` in `fps_interactions.cfg`, add three damage rings (lethal, heavy, light), and knock-back impulse on monsters and the player.
2. Self-damage: always enforced through `apply_grenade`, scaled by armor; add a camera shake and ear ringing (low-passed ambience duck) for the player.
3. Bounce: keep wall reflection through `collide`; add per-surface restitution (concrete, metal, wood) in config, impact sound with a limiter, and a minimum speed below which the grenade rolls.
4. Safety checks: fuse never starts mid-air in the player's hands without a throw; explosion inside geometry is clamped by line-of-sight.
5. Props and walls: grenade damage breaks G10 build walls and destructible props using the same damage request.
6. Tests: bounce angle and energy loss, self-damage falloff, armor absorption, wall-break damage, knock-back bounds.

## 13. G10 Cube Throw to Build Walls

1. Mode: holding the build key switches the thrown cube to a placement ghost; the existing `fps_throwables` rock path stays for plain throws.
2. Grid: 4 m wide, 3 m tall, 0.25 m thick wall pieces snapped to a world grid; placement validation rejects overlaps with geometry, doors, monsters, and the player.
3. Resource: each wall costs cubes; cubes are bought in the market or collected from rock pickups (`fps_weapon_pickups_spawn_rock`).
4. Instant build: Fortnite-style placement with a short rise animation (0.25 s) and a thud foley.
5. Breakable: every wall has hit points (500 for wood, 900 for concrete), takes damage from bullets, grenades, and monster attacks, shows crack stages by hit point thresholds, and shatters into debris particles with a noise event.
6. Monsters: nav obstruction updates when a wall appears or breaks; monsters attack blocking walls when no other path exists.
7. Limits: 16 active walls, oldest despawns first; all state in a fixed array with generation handles.
8. Rendering: instanced cube mesh with a procedural crack texture mask; ghost uses a translucent teal and red invalid tint.
9. Save: wall array stored in the save slot schema version bump with migration.
10. Tests: snap math, overlap rejection, damage stages, nav update hooks, capacity eviction, save roundtrip, OOM sweep.

## 14. Execution Order and Roles

| Order | Work | Role |
| :--- | :--- | :--- |
| 1 | G3 light switches, then G4 thermal | Role 5 Combat, AI and Audio |
| 2 | G5 doors, then G6 graffiti | Role 4 Gameplay and Encounter |
| 3 | G8 market, then G9 grenade overhaul, then G10 building | Role 5 Combat, AI and Audio |
| 4 | G7 jump scare director | Role 4 Gameplay and Encounter |
| 5 | Verification gate | Role 6 QA and Release |

## 15. Verification Gates

- `verify_compliance.ps1` reports 0 violations.
- `ninja -C build/ninja-debug` finishes with 0 warnings; `ctest` passes with 0 leaked bytes; `ninja-asan-ubsan` preset passes.
- 3,600-frame production GPU route shows zero steady-state allocations.
- Frame budget: under 0.8 ms combined added cost for G3 to G7 at 1080p.
- Package with `scripts/package_hospital_fps.ps1` and run the packaged smoke test.
- `PROJECT_MEMORY.md` updated and an atomic Conventional Commit created per workstream.

## 16. Risks

| Risk | Mitigation |
| :--- | :--- |
| 25k-polygon door too heavy for 20+ doors | Decimate to 6,000 triangles, share one mesh, instance per door |
| Graffiti licence ambiguity | Procedural generation first; log provenance for any external texture |
| Jump scares frustrate players | Budget, cooldown, reduced-scares toggle, capped damage |
| Build walls break nav and save compatibility | Nav invalidation hooks, schema migration, 16-wall cap |
| Dark rooms hurt readability | Binocular thermal view, flashlight, minimum ambient floor |
