# R06 Native Character Motion Evidence

Source/build: `f2d6ed649b5a3ebf0e853144976adb424965f863`, Debug Ninja, 960x540, `tr-TR`.
Executable, capture tool, scene, settings, cooked assets and shaders are bound by the [manifest](fps_r06_motion/manifest.json) and its five SHA256 catalogs.
The tracked source/config tree was clean during capture; exact temporary scenario configs and their hashes are recorded per frame.

| Profile | Frames | Visible result | Capture records |
| :--- | :--- | :--- | :--- |
| [Walk](../screenshots/fps_r06_motion/walk.gif) | 8 | Alternating leg/arm pose during approach | [Ticks/configs](fps_r06_motion/walk.json) |
| [Attack](../screenshots/fps_r06_motion/attack.gif) | 12 | Forward arm attack; health bar above head | [Ticks/configs](fps_r06_motion/attack.json) |
| [Hit](../screenshots/fps_r06_motion/hit.gif) | 10 | Training actor hit reaction and recovery | [Ticks/configs](fps_r06_motion/hit.json) |
| [Death](../screenshots/fps_r06_motion/death.gif) | 12 | Actor falls; pose continues after lethal damage | [Ticks/configs](fps_r06_motion/death.json) |
| [Crawler](../screenshots/fps_r06_motion/crawler.gif) | 8 | Low pitched posture distinct from upright zombie | [Ticks/configs](fps_r06_motion/crawler.json) |

These are 50 actual native GPU snapshots from deterministic fixed-step replays, assembled into timed looping GIFs. Original PNG frames remain beside each GIF.
GIF container timing/loop metadata is repaired without changing compressed frame image data; decoded frame counts and positive delays are checked by the tool.
All frame/config/GIF/tool/executable/catalog hashes were rechecked after capture. The temporary crawler scenario file was restored exactly.

Reproduce from the repository root after a successful Debug build:

```powershell
powershell -NoProfile -NonInteractive -ExecutionPolicy Bypass -File scripts/capture_fps_character_motion.ps1
```

The capture tool restores scenario bytes in a `finally` block and rejects failed/timed-out native capture processes.
The machine has NVIDIA RTX 4050 Laptop and Intel UHD adapters; the native capture path does not report the selected adapter, so no selected-device claim is made.

This establishes scripted motion visibility for R06, not normal runtime video, device audio, full-route performance or R16 acceptance.
Crawler posture is a configured root layer over the source rig, not four-limb IK. Weapon-specific grip/reload work remains R07; HUD label collisions remain R13/R14.
Collision dimensions, generation/reset behavior, independent palettes and route-budget regressions are covered in the [animation](fps_r06_animation_validation.md) and [navigation](fps_r06_navigation_validation.md) records.
Latest full Debug verification: 369 suites, 1004 cases, 642864 assertions; compliance zero, no build warnings/errors.
