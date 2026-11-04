# FPS Q03 Typed Scene Parity Validation

Date: 4 November 2026. Implementation commits: `d50a4e0`, `9deee98`, `3ae01ae`, `a1f0a8f`, `aff8e1b` plus the final shared-fixture working tree.

## Implemented and verified

- Added the shared `scene_json_reader` typed reader and removed the FPS-specific key/float scanner and its duplicate tests.
- Migrated the generic `scene_json_loader` away from its duplicate key/float parser; its entity walker now uses the shared reader and recursively applies full parent transforms.
- `Id` and `InteractPersistentId` are parsed directly as bounded `uint32_t`; `16777217`, `UINT32_MAX`, duplicate entity IDs, duplicate persistent IDs, fractional values and overflow have focused coverage.
- FPS scene loading recursively visits `Children` and stores full `Parent x Local` transform results. The rotated and non-uniformly scaled parent fixture verifies world position and scale.
- Role, profile, asset, primary/secondary socket, room, reach, local bounds and enabled state survive the editor JSON names into native ECS components.
- Native loading performs a temporary-world preflight before mutating the destination world, so schema and identity failures leave the destination component count unchanged.
- The editor DTO now serializes all three interaction bounds axes. Its self-test verifies persistent identity and bounds after a save/load round trip.
- `data/scenes/fps_typed_scene_parity.scene` is the common editor/native/standalone fixture. It contains two doors, two fridges and two gurneys below the same rotated and non-uniformly scaled parent.

## Commands and results

- Compliance verifier: passed with 0 violations.
- Ninja Debug: passed with warnings treated as errors.
- Focused `scene_json_reader`: 3 cases, 21 assertions, all passed.
- Focused `fps_scene_identity`: 3 cases, 5 assertions, all passed.
- Focused `fps_scene_json`: 5 cases, 70 assertions, all passed.
- Full CTest: passed in 14.11 seconds.
- Editor Debug build: passed with 0 warnings and 0 errors.
- Editor executable `--self-test`: exit code 0.
- Standalone `engine_app --headless --frames 2 --scene @scenes://fps_typed_scene_parity.scene`: exit code 0.

## Artifact hashes

- Common fixture: `488A15C0B44C6C47939C54EC3999ECE4F66BAEBDA11FE654A1ED0B0CA20685B5`
- `engine_test_runner.exe`: `BBB3B87D6CA8A8AB22DD9D4704849D3477C180083562C4B34189E44043DD0678`
- `engine_app.exe`: `9D2036FB0FA4BC708B2D5CB7F7205A6A8BFDFDC03051CB2648E416BFAD893E3B`

## Q03 result

Q03 code/test, runtime/content and acceptance gates pass. The common fixture is read by the C# serializer, the native FPS entry and the standalone executable; role counts, exact identities, enabled state, interaction values and transformed world positions are checked. Global editor/standalone gameplay parity remains open for Q16 and is not closed by this focused scene gate.
