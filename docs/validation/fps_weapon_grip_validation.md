# FPS Weapon Grip Correction — 2026-11-05

The viewmodel previously rotated the model offset around the eye. Arms and weapon
now rotate around a shared camera-local grip anchor. The configured presentation
offset identifies this anchor; the model root is derived by subtracting the rotated,
scaled model-space grip socket. Muzzle and magwell still derive from that same model.
Hand interaction IK consumes the resulting arms transform.

Fire animation now raises the barrel along the engine's positive-Z view direction.
Knife idle samples the knife pose on both sides of the animation blend, eliminating
the rifle pose at zero clip time. The knife has an upright authored config rotation.

Magazine export retains its parent body's origin. Cooking uses the body's bounds
for normalization, preserving assembled location and size. Previously each magazine
was independently centered, grounded and enlarged to unit size. This caused the
AK magazine to extend above the screen. AK, P90 and Glock parts were recooked.

Validation:

- Debug, Release and ASan/UBSan full CTest passed with the knife palette assertion.
- Debug: 382 suites, 1099 cases, 661279 assertions; compliance: zero violations.
- `python scripts/test_fps_weapon_frames.py` checks all three cooked magazines
  against source positions in their parent body frames.
- Grip regression covers all five slots and all five animation states under
  combined camera pitch, yaw and roll. Fire regression checks upward barrel motion.
- Native GPU captures inspected at 1280x720 for slots 1–5; the knife uses its own
  hand pose and the magazines remain assembled with the bodies.
- Local captures: `data/user/weapon_angle_before.bmp` and
  `data/user/weapon_angle_final_1.bmp` through `weapon_angle_final_5.bmp`.

The eight-question self-audit found no new allocation, ownership or bounds-sensitive
runtime operation. Transforms remain Vec3/Quat/Mat4, runtime tuning remains in config,
and the shared weapon pose remains authoritative for rendering and combat sockets.
