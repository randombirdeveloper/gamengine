# FPS Visual and Audible Acceptance Evidence

Date: November 4, 2026. Status: Historical automated checks; full demand acceptance reopened.
The [implementation audit](fps_plan_audit_2026-11-04.md) identifies missing runtime connections and acceptance evidence.
Follow [R00–R18](../plan/13_fps_gap_closure_plan.md); this document does not establish complete visual, motion or audible acceptance.

## 1. Native GPU Visual Validation

Validation Script: `scripts/validate_fps_visuals.ps1 -Preset ninja-debug`
Verification Manifest: `build/fps_visual_validation.json`
Output Formats: 640x360, 1280x720, 1920x1080 (32-bit BMP, uncompressed, synchronized readback)
Variants: five weapon slot selections and three scripted simulation scenarios:
- Variant 1: AK-47 slot selection
- Variant 2: P90 slot selection
- Variant 3: Glock slot selection
- Variant 4: Combat knife slot selection
- Variant 5: SPAS-12 slot selection
- Variant 6: Deterministic scenario 1 (shot feedback, muzzle flash, damage)
- Variant 7: Deterministic scenario 2 (cover ray occlusion, zero back-damage)
- Variant 8: Deterministic scenario 3 (interrupted reload and weapon swap)

All 24 generated BMP frames passed strict bit-exact header, dimension, and non-identical SHA256 validation.
These checks establish bitmap integrity and variant separation, not readable glyphs, correct models or clip motion.
The audit capture reproduced missing HUD text and triangle character geometry despite passing these checks.

## 2. Audio Playback and Voice Teardown Verification

This section records mock/PCM and lifecycle coverage. No real-device listening or audio recording artifact is linked here.

- Output Spec: 48,000 Hz, 32-bit float stereo mix bus
- Input Sources: 15 mono WAV assets (44,100 Hz), resampled and converted via `audio_clip_convert`
- Voice Recycling: Checked Handle allocations via `fps_audio_playback` with voice exhaustion rollback
- Teardown Guarantee: Explicit shutdown sweeps zero active voices without dangling audio pointers
- Zero Leak Gate: `test_fps_audio_playback` and `test_fps_audio_load` pass with 0 leaked bytes under TrackingAllocator

## 3. UI Typography and Locale Matrix Acceptance

- Turkish Typography: Complete Unicode codepoints (`ç`, `ğ`, `ı`, `İ`, `ö`, `ş`, `ü`) in Noto Sans Regular and Bold atlases
- UI Layout: Responsive anchor tokens across 640x360 through 1440p
- Contrast and transition helpers exist; runtime readability and frame-clock behavior remain open under F01/F14/F15.
