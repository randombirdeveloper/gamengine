# FPS Loadout, Balance and Minimap Plan

Base commit: b65553c. Scope: examples/fps and data/ only; the engine core stays untouched.

## Goals

1. Two carried firearms plus an always-available knife, shown as a top HUD loadout strip with weapon thumbnails.
2. Every firearm shipped with the module (AK-47, P90, Glock, Shotgun, Sniper) lies on the floor at start.
3. The cube (rock) pickup must not break the game and must be a throwable item.
4. Shotgun: shorter effective range, higher close-range damage.
5. Per-weapon recoil and spread retuned so each weapon feels distinct and controllable.
6. Grenade: more damage, bigger radius, damages the player (self damage stays on).
7. Monsters: more damage, smarter AI (earlier detection, longer memory, faster reaction).
8. Minimap: top-down HUD map with walls, doors, player arrow, monsters and pickups.

## Work Packages

| ID | Package | Main files | Exit gate |
| :--- | :--- | :--- | :--- |
| L00 | Loadout model: two firearm carry slots, swap and drop rules, number-key mapping (1, 2 firearms, 3 knife) | fps_weapon, fps_weapon_pickups, fps_game_events, fps_input, fps_game | unit tests, no crash on any key |
| L01 | World start: all five firearms placed on the floor near spawn, player starts with knife only | fps_weapon_pickups, fps_game_lifecycle, fps_level.cfg | pickup tests |
| L02 | Weapon thumbnails: cooked icon textures per weapon and HUD loadout strip | scripts, data/assets/textures, fps_hud_layout, fps_ui_hud_widgets | HUD layout tests, GPU snapshot |
| C00 | Cube bug: reproduce with a regression test, fix root cause, make the cube a throwable | fps_game_items, fps_interaction_state, fps_throwables | regression test, ASan clean |
| B00 | Shotgun range and close damage | fps_weapons.cfg, fps_shot, fps_weapon_settings | fps_shot tests |
| B01 | Recoil and spread profiles | fps_recoil, fps_weapons.cfg | recoil tests |
| B02 | Grenade damage, radius and self damage | fps_throwables.cfg, fps_game_items | throwable tests |
| B03 | Monster damage and AI | fps_monster_defs, fps_monster_simulation, fps_monster_navigation | simulation tests |
| M00 | Minimap model: world-to-map transform, clipping, marker list | new fps_minimap | unit tests incl. OOM |
| M01 | Minimap rendering in the HUD batch | fps_ui_hud_widgets, fps_ui_renderer | GPU snapshot |

## Rules For Every Package

- No comments, no magic literals, files at or under 300 lines, 1:1 header and source, tests in the paired test file.
- Tunable numbers live in data/configs and are validated on load; text goes through en-US and tr-TR locale catalogs.
- Every package ends with compliance, Debug Ninja build, CTest, PROJECT_MEMORY.md update and an atomic commit.

## Detailed Sub-Plans

- Packages L00, L01, C00: [`docs/plan/19a_fps_loadout_pickups_cube_plan.md`](./19a_fps_loadout_pickups_cube_plan.md)
- Packages B00, B01, B02, B03: [`docs/plan/19b_fps_balance_weapons_grenade_monsters_plan.md`](./19b_fps_balance_weapons_grenade_monsters_plan.md)
- Packages L02, M00, M01: [`docs/plan/19c_fps_hud_inventory_minimap_plan.md`](./19c_fps_hud_inventory_minimap_plan.md)

## Design Decisions

- Loadout: `FpsWeaponInventory.loadout` holds two weapon types or the empty marker. Picking a third firearm drops the active one (or the other one when the knife is active).
- Number keys select loadout positions, not weapon types; the knife is position three.
- Thumbnails are small cooked textures sampled by the UI batch; no runtime model rendering is needed.
- The cube is carried as a throwable count and thrown with the throw-cube action; it can never stay in a half-selected state.
- Minimap is dimension-agnostic: it projects Vec3 positions onto the XZ plane through a pure function, so a 3D variant reuses it.
