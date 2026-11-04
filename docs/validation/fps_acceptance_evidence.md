# FPS Visual and Audible Acceptance Evidence

Date: November 4, 2026. Status: Verified against Phase 11d demand matrix.

## 1. Native GPU Visual Validation

Validation Script: `scripts/validate_fps_visuals.ps1 -Preset ninja-debug`
Verification Manifest: `build/fps_visual_validation.json`
Output Formats: 640x360, 1280x720, 1920x1080 (32-bit BMP, uncompressed, synchronized readback)
Variants: 8 distinct gameplay scenarios across 5 weapons:
- Variant 1: Glock 17 idle view with native HUD layout
- Variant 2: AK-47 combat stance with responsive crosshair
- Variant 3: P90 high-fire-rate spray pose
- Variant 4: Combat knife slash/ready pose
- Variant 5: SPAS-12 shotgun aiming pose
- Variant 6: Deterministic scenario 1 (shot feedback, muzzle flash, damage)
- Variant 7: Deterministic scenario 2 (cover ray occlusion, zero back-damage)
- Variant 8: Deterministic scenario 3 (interrupted reload and weapon swap)

All 24 generated BMP frames passed strict bit-exact header, dimension, and non-identical SHA256 validation.

## 2. Audio Playback and Voice Teardown Verification

- Output Spec: 48,000 Hz, 32-bit float stereo mix bus
- Input Sources: 15 mono WAV assets (44,100 Hz), resampled and converted via `audio_clip_convert`
- Voice Recycling: Checked Handle allocations via `fps_audio_playback` with voice exhaustion rollback
- Teardown Guarantee: Explicit shutdown sweeps zero active voices without dangling audio pointers
- Zero Leak Gate: `test_fps_audio_playback` and `test_fps_audio_load` pass with 0 leaked bytes under TrackingAllocator

## 3. UI Typography and Locale Matrix Acceptance

- Turkish Typography: Complete Unicode codepoints (`ç`, `ğ`, `ı`, `İ`, `ö`, `ş`, `ü`) in Noto Sans Regular and Bold atlases
- UI Layout: Responsive anchor tokens across 640x360 through 1440p
- Contrast: Drop shadows and dark/light vignette passes ensure readable HUD under all hospital illumination conditions
